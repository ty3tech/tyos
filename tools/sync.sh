source "$GTRPAL_DIR/tools/util.sh"

# eval "$(ssh-agent -s)"
# ssh-add

tcd "$GTRPAL_DIR/build"
git fetch
git pull
git submodule sync --recursive
git submodule update --init --recursive
