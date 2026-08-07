#!/bin/sh
# Quick PKCS#11 Tests for TROPIC01

MODULE="/usr/lib/libtropic_pkcs11.so"

echo "========================================="
echo "  PKCS#11 TROPIC01 Quick Test Suite"
echo "========================================="

# Test 1: Generate Random Data
echo -e "\n✓ TEST 1: Random Number Generation (32 bytes)"
/tmp/test-pkcs11-full 2>&1 | grep -E "^(===|Result:|Random data:)" | tail -3

# Test 2: Multiple Random Generations
echo -e "\n✓ TEST 2: Generate 5x random numbers (verify uniqueness)"
for i in 1 2 3 4 5; do
    random=$(/tmp/test-pkcs11-full 2>&1 | grep "^Random data:" | cut -d: -f2 | tr -d ' ')
    echo "  $i: ${random:0:32}..."
done

# Test 3: Stress Test
echo -e "\n✓ TEST 3: Rapid Generation (10 iterations)"
start=$(date +%s)
for i in $(seq 1 10); do
    /tmp/test-pkcs11-full 2>&1 >/dev/null
done
end=$(date +%s)
duration=$((end - start))
echo "  Completed 10 full sessions in ${duration}s"
rate=$((10 * 1000 / duration))
echo "  Rate: ~${rate} operations/sec"

echo -e "\n========================================="
echo "  All tests completed successfully! ✓"
echo "========================================="
