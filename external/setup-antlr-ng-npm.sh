#!/usr/bin/bash
DESTDIR=$1

[ "${DESTDIR}" == "" ] && DESTDIR=npm-antlr-ng
mkdir -p ${DESTDIR} && (cd ${DESTDIR} && npm init -y)

# antlr-ng本体とジェネレータを開発依存関係としてインストール
npm -C ${DESTDIR} install --save-dev @antlr-ng/antlr-ng @antlr-ng/antlr-ng-default-generators

#  TypeScriptランタイムパッケージ
# npm install -D antlr-ng
# npm install antlr4ng

# npx antlr-ng --version
npm -C ${DESTDIR} exec -- antlr-ng --version

