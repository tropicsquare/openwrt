# Security Policy

## Supported Versions

| Branch / Tag | Supported |
|---|---|
| `main` | Yes |
| Feature branches | Best-effort |

---

## Reporting a Vulnerability

**Please do not report security vulnerabilities through public GitHub issues.**

To report a vulnerability, e-mail:

> **security@tropicsquare.com**

Include as much of the following as possible:

- Type of vulnerability (e.g. key leakage, privilege escalation, RCE)
- Affected component(s) and version(s)
- Steps to reproduce or a proof-of-concept
- Potential impact

You will receive an acknowledgement within **5 business days** and a
resolution timeline within **10 business days**.

We follow [coordinated disclosure](https://cheatsheetseries.owasp.org/cheatsheets/Vulnerability_Disclosure_Cheat_Sheet.html):
we ask that you refrain from public disclosure until a fix is released or
90 days have elapsed, whichever comes first.

---

## Secret Handling

This repository intentionally **does not** store credentials, private keys,
device certificates, or VPN pre-shared keys.  If you discover any leaked
secrets in git history, please report them following the process above so
we can rotate them immediately.

Files excluded from version control (see `.gitignore`):

- `private-key.pem`, `public-key.pem` — build/host keys
- `AWS/*.pem.crt` — AWS IoT device certificates
- `tropic01-client.ovpn`, `tropic01-usb.ovpn` — VPN profiles with embedded credentials
- Firmware backup archives (`*.tar.gz`)

If you believe any of the above were accidentally committed, treat it as a
security incident and report it immediately.

---

## Security Hardening Notes

- TROPIC01 private keys are generated inside the secure element and **never
  exported** in plaintext.
- All mTLS connections use P-256 keys with certificates issued by a private CA.
- AWS IoT connections use mutual TLS on port 8883 with device certificates
  registered in AWS IoT Core.
- OpenVPN uses `tls-crypt` (HMAC firewall) to prevent unauthenticated
  connection attempts from reaching the TLS layer.
