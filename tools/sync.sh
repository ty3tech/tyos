source "$GTRPAL_DIR/tools/util.sh"

eval "$(ssh-agent -s)"

if [[ $SSH_KEY_ADDED -eq 1 ]]; then
    echo "adding ssh key to agent"
    ssh-add
    export SSH_KEY_ADDED=1
fi

echo "pulling from remote repository..."
tcd "$GTRPAL_DIR/build"
git fetch
git pull

git submodule sync --recursive
git submodule update --init --recursive

echo "pushing to remote repository..."
git push

#git submodule foreach git push