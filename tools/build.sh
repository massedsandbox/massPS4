#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/.."
mkdir -p build
php src/profile.php > build/profile.json
npx --yes --package typescript@5.9.3 tsc src/ui.ts --target ES2020 --lib ES2020,DOM --strict --outDir build
python tools/package_ui.py --js build/ui.js --profile build/profile.json --out build/index.html
java tools/Validate.java build/index.html
echo "UI package ready: build/index.html"
