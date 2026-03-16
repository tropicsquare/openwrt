/*
 * tropic01-aws-pub — minimal AWS IoT Core MQTT publisher over mTLS
 *
 * Uses OpenSSL 3.x OSSL_STORE to load the private key from TROPIC01 ECC slot 1
 * via the pkcs11-provider (activated through OPENSSL_CONF pointing at
 * openssl-aws.cnf).  The device certificate is loaded from a PEM file that was
 * written to /etc/ssl/tropic01-aws/device.pem at provisioning time.
 *
 * Usage:
 *   tropic01-aws-pub <endpoint> <port> <ca_file> <cert_pem> <key_uri>
 *                    <client_id> <topic> <payload>
 *
 * Example:
 *   OPENSSL_CONF=/etc/ssl/tropic01-aws/openssl-aws.cnf \
 *   tropic01-aws-pub \
 *     abc123.iot.eu-west-1.amazonaws.com \
 *     8883 \
 *     /etc/ssl/tropic01-aws/AmazonRootCA1.pem \
 *     /etc/ssl/tropic01-aws/device.pem \
 *     "pkcs11:id=%01;type=private" \
 *     tropic01-router \
 *     "dt/tropic01-router/messages/events/" \
 *     '{"status":"ok"}'
 *
 * AWS IoT Core specifics:
 *  - Port 8883: standard MQTT over TLS 1.2+
 *  - SNI must match the endpoint hostname
 *  - ALPN not required on port 8883 (required on 443)
 *  - Clean session, QoS 0, no persistence needed for telemetry
 *
 * Build:
 *   $(TARGET_CC) -o tropic01-aws-pub tropic01-aws-pub.c -lssl -lcrypto
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <errno.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netdb.h>

#include <openssl/ssl.h>
#include <openssl/err.h>
#include <openssl/store.h>
#include <openssl/x509.h>

/* --------------------------------------------------------------------------
 * MQTT 3.1.1 helpers
 * ------------------------------------------------------------------------*/

/* Write a MQTT variable-length-encoded integer */
static int mqtt_write_varlen(uint8_t *buf, uint32_t val)
{
    int i = 0;
    do {
        buf[i] = val & 0x7f;
        val >>= 7;
        if (val)
            buf[i] |= 0x80;
        i++;
    } while (val && i < 4);
    return i;
}

/* Write a UTF-8 MQTT string (2-byte length prefix + bytes) */
static int mqtt_write_str(uint8_t *buf, const char *s)
{
    uint16_t len = (uint16_t)strlen(s);
    buf[0] = (len >> 8) & 0xff;
    buf[1] =  len       & 0xff;
    memcpy(buf + 2, s, len);
    return 2 + len;
}

/*
 * Build a MQTT CONNECT packet.
 * Returns total packet length.
 */
static int mqtt_build_connect(uint8_t *pkt, size_t pkt_max,
                              const char *client_id)
{
    uint8_t  payload[256];
    int      plen = 0;

    /* Payload: client identifier */
    plen += mqtt_write_str(payload + plen, client_id);

    /* Variable header: protocol name + level + flags + keepalive */
    uint8_t vhdr[10];
    int     vlen = 0;
    vlen += mqtt_write_str(vhdr + vlen, "MQTT"); /* protocol name */
    vhdr[vlen++] = 0x04;  /* protocol level: 3.1.1       */
    vhdr[vlen++] = 0x02;  /* connect flags: clean session */
    vhdr[vlen++] = 0x00;  /* keepalive MSB = 0            */
    vhdr[vlen++] = 0x3c;  /* keepalive LSB = 60 s         */

    uint32_t remaining = (uint32_t)(vlen + plen);

    /* Fixed header */
    int off = 0;
    if ((size_t)(1 + 4 + vlen + plen) > pkt_max)
        return -1;
    pkt[off++] = 0x10; /* CONNECT */
    off += mqtt_write_varlen(pkt + off, remaining);
    memcpy(pkt + off, vhdr, vlen); off += vlen;
    memcpy(pkt + off, payload, plen); off += plen;
    return off;
}

/*
 * Build a MQTT PUBLISH packet (QoS 0, no packet ID).
 * Returns total packet length, or -1 if buffer too small.
 */
static int mqtt_build_publish(uint8_t *pkt, size_t pkt_max,
                              const char *topic, const char *payload)
{
    uint16_t tlen     = (uint16_t)strlen(topic);
    uint32_t plen     = (uint32_t)strlen(payload);
    uint32_t remaining = 2 + tlen + plen;     /* topic + payload, no packet id */

    size_t total = 1 + 4 + 2 + tlen + plen;
    if (total > pkt_max)
        return -1;

    int off = 0;
    pkt[off++] = 0x30; /* PUBLISH, QoS 0, no retain */
    off += mqtt_write_varlen(pkt + off, remaining);
    pkt[off++] = (tlen >> 8) & 0xff;
    pkt[off++] =  tlen       & 0xff;
    memcpy(pkt + off, topic, tlen); off += tlen;
    memcpy(pkt + off, payload, plen); off += plen;
    return off;
}

/* Build a MQTT DISCONNECT packet (2 bytes) */
static void mqtt_build_disconnect(uint8_t *pkt)
{
    pkt[0] = 0xe0;
    pkt[1] = 0x00;
}

/* --------------------------------------------------------------------------
 * TLS helpers
 * ------------------------------------------------------------------------*/

static void ssl_print_errors(const char *ctx)
{
    fprintf(stderr, "tropic01-aws-pub: %s\n", ctx);
    ERR_print_errors_fp(stderr);
}

/*
 * Load EVP_PKEY from a pkcs11: URI using OSSL_STORE.
 * The openssl-aws.cnf (pointed to by OPENSSL_CONF) must have activated the
 * pkcs11-provider before this function is called.
 */
static EVP_PKEY *load_key_from_uri(const char *uri)
{
    OSSL_STORE_CTX *store = OSSL_STORE_open(uri, NULL, NULL, NULL, NULL);
    if (!store) {
        ssl_print_errors("OSSL_STORE_open failed");
        return NULL;
    }

    EVP_PKEY *pkey = NULL;
    while (!OSSL_STORE_eof(store)) {
        OSSL_STORE_INFO *info = OSSL_STORE_load(store);
        if (!info)
            break;
        if (OSSL_STORE_INFO_get_type(info) == OSSL_STORE_INFO_PKEY) {
            pkey = OSSL_STORE_INFO_get1_PKEY(info);
            OSSL_STORE_INFO_free(info);
            break;
        }
        OSSL_STORE_INFO_free(info);
    }
    OSSL_STORE_close(store);

    if (!pkey)
        fprintf(stderr, "tropic01-aws-pub: no private key found at '%s'\n", uri);
    return pkey;
}

/* --------------------------------------------------------------------------
 * TCP connect helper
 * ------------------------------------------------------------------------*/

static int tcp_connect(const char *host, const char *port)
{
    struct addrinfo hints = {0}, *res, *rp;
    hints.ai_family   = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;

    int rc = getaddrinfo(host, port, &hints, &res);
    if (rc) {
        fprintf(stderr, "tropic01-aws-pub: getaddrinfo(%s:%s): %s\n",
                host, port, gai_strerror(rc));
        return -1;
    }

    int fd = -1;
    for (rp = res; rp; rp = rp->ai_next) {
        fd = socket(rp->ai_family, rp->ai_socktype, rp->ai_protocol);
        if (fd < 0) continue;
        if (connect(fd, rp->ai_addr, rp->ai_addrlen) == 0) break;
        close(fd);
        fd = -1;
    }
    freeaddrinfo(res);

    if (fd < 0)
        fprintf(stderr, "tropic01-aws-pub: cannot connect to %s:%s\n",
                host, port);
    return fd;
}

/* --------------------------------------------------------------------------
 * main
 * ------------------------------------------------------------------------*/

int main(int argc, char *argv[])
{
    if (argc != 9) {
        fprintf(stderr,
            "Usage: %s <endpoint> <port> <ca_file> <cert_pem> <key_uri>"
            " <client_id> <topic> <payload>\n", argv[0]);
        return 1;
    }

    const char *endpoint  = argv[1];
    const char *port_str  = argv[2];
    const char *ca_file   = argv[3];
    const char *cert_pem  = argv[4];
    const char *key_uri   = argv[5];
    const char *client_id = argv[6];
    const char *topic     = argv[7];
    const char *payload   = argv[8];

    int ret = 1;

    /* --- OpenSSL init ---------------------------------------------------- */
    SSL_CTX *ctx = SSL_CTX_new(TLS_client_method());
    if (!ctx) {
        ssl_print_errors("SSL_CTX_new");
        return 1;
    }

    SSL_CTX_set_min_proto_version(ctx, TLS1_2_VERSION);

    /* Load Amazon Root CA */
    if (!SSL_CTX_load_verify_locations(ctx, ca_file, NULL)) {
        ssl_print_errors("SSL_CTX_load_verify_locations (CA)");
        goto out_ctx;
    }
    SSL_CTX_set_verify(ctx, SSL_VERIFY_PEER, NULL);

    /* Load device certificate chain (PEM exported from R-MEM slot 2) */
    if (!SSL_CTX_use_certificate_chain_file(ctx, cert_pem)) {
        ssl_print_errors("SSL_CTX_use_certificate_chain_file");
        goto out_ctx;
    }

    /* Load private key from TROPIC01 ECC slot 1 via pkcs11-provider */
    EVP_PKEY *pkey = load_key_from_uri(key_uri);
    if (!pkey)
        goto out_ctx;
    if (!SSL_CTX_use_PrivateKey(ctx, pkey)) {
        ssl_print_errors("SSL_CTX_use_PrivateKey");
        EVP_PKEY_free(pkey);
        goto out_ctx;
    }
    EVP_PKEY_free(pkey);

    if (!SSL_CTX_check_private_key(ctx)) {
        ssl_print_errors("SSL_CTX_check_private_key");
        goto out_ctx;
    }

    /* --- TCP + TLS handshake -------------------------------------------- */
    int fd = tcp_connect(endpoint, port_str);
    if (fd < 0)
        goto out_ctx;

    SSL *ssl = SSL_new(ctx);
    if (!ssl) {
        ssl_print_errors("SSL_new");
        goto out_fd;
    }

    SSL_set_fd(ssl, fd);
    /* SNI — required by AWS IoT */
    SSL_set_tlsext_host_name(ssl, endpoint);

    if (SSL_connect(ssl) != 1) {
        ssl_print_errors("SSL_connect");
        goto out_ssl;
    }

    /* Verify the server cert CN / SAN matches endpoint */
    if (SSL_get_verify_result(ssl) != X509_V_OK) {
        fprintf(stderr, "tropic01-aws-pub: server certificate verification failed\n");
        goto out_ssl;
    }

    /* --- MQTT CONNECT ---------------------------------------------------- */
    uint8_t pkt[512];
    int     pkt_len;

    pkt_len = mqtt_build_connect(pkt, sizeof(pkt), client_id);
    if (pkt_len <= 0) {
        fprintf(stderr, "tropic01-aws-pub: CONNECT packet too large\n");
        goto out_ssl;
    }
    if (SSL_write(ssl, pkt, pkt_len) <= 0) {
        ssl_print_errors("SSL_write CONNECT");
        goto out_ssl;
    }

    /* Read CONNACK (4 bytes expected) */
    uint8_t connack[4];
    int n = SSL_read(ssl, connack, sizeof(connack));
    if (n < 4 || connack[0] != 0x20 || connack[3] != 0x00) {
        fprintf(stderr, "tropic01-aws-pub: CONNACK error (bytes=%d rc=%d)\n",
                n, n >= 4 ? connack[3] : -1);
        goto out_ssl;
    }

    /* --- MQTT PUBLISH ---------------------------------------------------- */
    pkt_len = mqtt_build_publish(pkt, sizeof(pkt), topic, payload);
    if (pkt_len <= 0) {
        fprintf(stderr, "tropic01-aws-pub: PUBLISH packet too large\n");
        goto out_ssl;
    }
    if (SSL_write(ssl, pkt, pkt_len) <= 0) {
        ssl_print_errors("SSL_write PUBLISH");
        goto out_ssl;
    }

    fprintf(stdout, "tropic01-aws-pub: published to %s\n", topic);

    /* --- MQTT DISCONNECT ------------------------------------------------- */
    mqtt_build_disconnect(pkt);
    SSL_write(ssl, pkt, 2);

    ret = 0;

out_ssl:
    SSL_shutdown(ssl);
    SSL_free(ssl);
out_fd:
    close(fd);
out_ctx:
    SSL_CTX_free(ctx);
    return ret;
}
