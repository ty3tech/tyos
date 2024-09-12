source "$GTRPAL_DIR/tools/util.sh"

eval "$(ssh-agent -s)"

if [[ -z "$SSH_KEY_ADDED" ]]; then
    echo "adding ssh key to agent"
    ssh-add
    export SSH_KEY_ADDED=1
fi

tcd "$GTRPAL_DIR/build"
git fetch
git pull
git submodule sync --recursive
git submodule update --init --recursive
