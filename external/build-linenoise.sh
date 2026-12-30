#!/usr/bin/bash

selfdir="$(cd -P -- "$(dirname -- "$0")" && pwd -P)"
source ${selfdir}/unzip.rc
source ${selfdir}/untar.rc

DLCMD="wget --content-disposition -c -nv"
cmd() {
    echo $* 1>&2
    echo $*
    $*
}

URL="https://github.com/antirez/linenoise/archive/refs/tags/2.0.tar.gz"
LANG=C FILE=$( ${DLCMD} "${URL}" 2>&1|awk -F'"' '{print $2}' );
NAME=${URL##*/}
[ -z "${FILE}" ] && FILE=$(ls *${NAME})
if [[ "${FILE}" =~ ^(.*[0-9])\.([a-zA-Z0-9.]+)$ ]]; then
  STEM="${BASH_REMATCH[1]}"  # appname1-4.13.2
  EXT="${BASH_REMATCH[2]}"   # tar.gz
fi
if [[ -z "${EXT}" || -z "${STEM}" ]]; then
    EXT=${FILE##*.}
    STEM=${FILE%.*}
fi
DST_DIR="${STEM%-source}-source"
echo "FILE=${FILE} HEAD=${FILE%%${NAME}} NAME=${NAME} STEM=${STEM} EXT=${EXT} DST_DIR=${DST_DIR}"
rm -rf "${DST_DIR}"

if [[ "${EXT}" == "zip" ]]; then
    EXTRACTED_DIR=$(fn_unzip ${FILE} ${DST_DIR})
else
    EXTRACTED_DIR=$(fn_untar ${FILE} ${DST_DIR})
fi
BUILD_DIR="./build-$(basename ${STEM})"
echo "EXTRACTED_DIR=${EXTRACTED_DIR} BUILD_DIR=${BUILD_DIR}"

[ -z "${CC}" ] && CC=gcc
[ -z "${AR}" ] && AR=ar

#
# build to BUILD_DIR
#
rm -rf ${BUILD_DIR}
mkdir -p ${BUILD_DIR}
NOW_DATE=$(date '+%Y%m%d_%H%M%S')
LOG_FILE=${BUILD_DIR}/${BUILD_DIR}.build.${NOW_DATE}.log
cmd mkdir -p "${BUILD_DIR}" > ${LOG_FILE}
cmd ${CC} -c -O2 -fPIC \
        -I${EXTRACTED_DIR} \
        ${EXTRACTED_DIR}/linenoise.c \
        -o ${BUILD_DIR}/linenoise.o \
        >> ${LOG_FILE}
cmd ${AR} rcs ${BUILD_DIR}/liblinenoise.a ${BUILD_DIR}/linenoise.o \
        >> ${LOG_FILE}
cmd cp -a ${EXTRACTED_DIR}/*.h ${BUILD_DIR} \
        >> ${LOG_FILE}

#
# install to DESTDIR
#
DESTDIR=${selfdir}
cmd echo "DESTDIR=${DESTDIR}" >> ${LOG_FILE}
export DESTDIR="${DESTDIR}";
cmd mkdir -p ${DESTDIR}/include >> ${LOG_FILE}
cmd mkdir -p ${DESTDIR}/lib >> ${LOG_FILE}
cmd cp -a ${BUILD_DIR}/linenoise.h ${DESTDIR}/include >> ${LOG_FILE}
cmd cp -a ${BUILD_DIR}/liblinenoise.a ${DESTDIR}/lib >> ${LOG_FILE}
echo "LOG_FILE=${LOG_FILE}"

