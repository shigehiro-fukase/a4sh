#!/usr/bin/sh

# パッケージリストの更新と仮のNode.js/npmのインストール
sudo apt update
sudo apt install -y nodejs npm

# バージョン管理ツール「n」をグローバルインストール
sudo npm install -g n

# 最新の安定版（LTS）のNode.jsとnpmをインストール
sudo n lts

# 最初に入れた古いapt版のパッケージを削除して整理
sudo apt purge -y nodejs npm
sudo apt autoremove -y

hash -r
node -v
npm -v

