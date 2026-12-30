#!/bin/zsh
cd -- "${0:A:h}"
if ! python3 tools/asset-library/serve.py --open; then
    print '素材馆没有打开，请保留上面的错误信息。按回车关闭。'
    read -r
    exit 1
fi
