#!/usr/bin/env bash
set -euo pipefail

SCRIPT_DIR="$(cd -- "$(dirname -- "${BASH_SOURCE[0]}")" && pwd)"
cd "$SCRIPT_DIR"

show_help() {
  cat <<'EOF'
Uso: ./run.sh [OPCION]

Ejecuta el emulador y calculadora RPN ZL-69 en Linux.

Opciones:
  --cli         Inicia el modo interactivo en consola (por defecto).
  --demo        Ejecuta una demostracion automatica y muestra el estado final.
  --help, -h    Muestra esta ayuda y sale.

Ejemplos:
  ./run.sh
  ./run.sh --demo
  ./run.sh --help
EOF
}

MODE="${1:-cli}"

case "$MODE" in
  --help|-h)
    show_help
    exit 0
    ;;
  --cli|cli)
    if [[ -x "./build/zl69" ]]; then
      exec ./build/zl69
    elif [[ -f "./build/zl69.exe" ]]; then
      exec ./build/zl69.exe
    else
      echo "Error: no se encontro ./build/zl69. Ejecuta primero ./compile.sh" >&2
      exit 1
    fi
    ;;
  --demo|demo)
    if [[ -x "./build/zl69" ]]; then
      exec ./build/zl69 --demo
    elif [[ -f "./build/zl69.exe" ]]; then
      exec ./build/zl69.exe --demo
    else
      echo "Error: no se encontro ./build/zl69. Ejecuta primero ./compile.sh" >&2
      exit 1
    fi
    ;;
  *)
    echo "Opcion desconocida: $MODE" >&2
    show_help
    exit 1
    ;;
esac