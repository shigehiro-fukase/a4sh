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

URL="https://www.thrysoee.dk/editline/libedit-20260512-3.1.tar.gz"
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

[ -z "${MAKE}" ] && MAKE=make

#
# build to BUILD_DIR
#
EXTRACTED_DIR_PATH="$(cd ${EXTRACTED_DIR} && pwd -P)"
echo "EXTRACTED_DIR_PATH=${EXTRACTED_DIR_PATH}"
rm -rf ${BUILD_DIR}
mkdir -p ${BUILD_DIR}
BUILD_DIR_PATH="$(cd ${BUILD_DIR} && pwd -P)"
echo "BUILD_DIR_PATH=${BUILD_DIR_PATH}"
NOW_DATE=$(date '+%Y%m%d_%H%M%S')
LOG_FILE=${BUILD_DIR_PATH}/${BUILD_DIR}.build.${NOW_DATE}.log
cmd mkdir -p "${BUILD_DIR}" > ${LOG_FILE}
(
cmd cd ${BUILD_DIR_PATH} >> ${LOG_FILE}
cmd ${EXTRACTED_DIR_PATH}/configure --prefix=/usr/local >> ${LOG_FILE}
cmd ${MAKE} -j$(nproc) >> ${LOG_FILE}
)


#
# install to DESTDIR
#
DESTDIR=${selfdir}
cmd echo "DESTDIR=${DESTDIR}" >> ${LOG_FILE}
(
cmd cd ${BUILD_DIR_PATH} >> ${LOG_FILE}
cmd ${MAKE} DESTDIR=${DESTDIR} prefix=/ install >> ${LOG_FILE}
)
echo "LOG_FILE=${LOG_FILE}"

