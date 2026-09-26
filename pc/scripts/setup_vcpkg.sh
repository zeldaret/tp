set -euo pipefail
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PC_DIR="$(cd "$SCRIPT_DIR/.." && pwd)"
ENV_VAR_NAME="VCPKG_COURAGE_REBORN"
CHOSEN_PATH="${1:-}"
PERSIST_ENV=0
if [[ -n "$CHOSEN_PATH" ]]; then
    if [[ -d "$CHOSEN_PATH" ]]; then
        TARGET_DIR="$CHOSEN_PATH"
        PERSIST_ENV=1
    elif [[ -f "$CHOSEN_PATH" ]]; then
        echo "$CHOSEN_PATH is a file; you cannot use this location."
        exit 1
    else
        echo "$CHOSEN_PATH is not a real directory."
        exit 1
    fi
else
    TARGET_DIR="$PC_DIR"
fi
cd "$TARGET_DIR"
if [[ ! -d "$TARGET_DIR/vcpkg" ]]; then
    git clone https://github.com/Microsoft/vcpkg.git
fi
cd vcpkg
./bootstrap-vcpkg.sh
if [[ "$PERSIST_ENV" -eq 1 ]]; then
    VCPKG_DIR="$(pwd)"
    if [[ -n "${ZSH_VERSION:-}" || "$SHELL" == */zsh ]]; then
        PROFILE_FILE="$HOME/.zshrc"
    elif [[ -f "$HOME/.bashrc" ]]; then
        PROFILE_FILE="$HOME/.bashrc"
    else
        PROFILE_FILE="$HOME/.profile"
    fi
    if grep -q "export $ENV_VAR_NAME=" "$PROFILE_FILE" 2>/dev/null; then
        sed -i.bak "/export $ENV_VAR_NAME=/d" "$PROFILE_FILE"
    fi
    echo "export $ENV_VAR_NAME=\"$VCPKG_DIR\"" >> "$PROFILE_FILE"
    echo ""
    echo "Persisting $ENV_VAR_NAME=$VCPKG_DIR to $PROFILE_FILE."
    echo "Run 'source $PROFILE_FILE' or open a new terminal / restart your IDE for this to take effect."
fi
