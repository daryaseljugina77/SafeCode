#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
COMMON=(FileManager.cpp Progress.cpp Task.cpp Seed.cpp DataTransaction.cpp)
g++ -std=c++17 -Wall -Wextra -pedantic -O0 -g tests/storage_smoke.cpp "${COMMON[@]}" -o "$OUT/storage_smoke"
g++ -std=c++17 -Wall -Wextra -pedantic -O0 -g tests/transaction_test.cpp "${COMMON[@]}" -o "$OUT/transaction_test"
g++ -std=c++17 -Wall -Wextra -pedantic -O0 -g tests/service_test.cpp SafeCodeService.cpp "${COMMON[@]}" -o "$OUT/service_test"
g++ -std=c++17 -Wall -Wextra -pedantic -O0 -g tests/auth_service_test.cpp AuthService.cpp -lcrypto -o "$OUT/auth_service_test"
for test in storage_smoke transaction_test service_test auth_service_test; do
  "$OUT/$test"
done
