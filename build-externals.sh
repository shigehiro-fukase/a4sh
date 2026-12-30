#!/usr/bin/bash

script=$(basename $0)
STEM=${script%.*}
echo $STEM

cmd() {
    echo $* 1>&2
    echo $*
    $*
}
NOW_DATE=$(date '+%Y%m%d_%H%M%S')
(cd external; \
LOG_FILE=${STEM}-${NOW_DATE}.log; \
cmd ./build-antlr4-runtime-c++.sh | tee -a ${LOG_FILE}; \
cmd ./build-libedit.sh | tee -a ${LOG_FILE}; \
cmd ./build-linenoise.sh | tee -a ${LOG_FILE}; \
cmd ./build-replxx.sh | tee -a ${LOG_FILE}; \
echo "LOG_FILE=${LOG_FILE}"; \
)

