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

URL="https://github.com/AmokHuginnsson/replxx/archive/refs/tags/release-0.0.4.tar.gz"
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

CMAKE_FILE=$(find ${EXTRACTED_DIR} -name "CMakeLists.txt"|head -1)
CMAKE_DIR=$(dirname ${CMAKE_FILE})
echo "CMAKE_FILE=${CMAKE_FILE} CMAKE_DIR=${CMAKE_DIR}"

#
# build to BUILD_DIR
#
( \
cd ${CMAKE_DIR} ; \
find . -name "CMakeCache.txt" \
    -o -name "CMakeFiles" \
    -o -name "cmake_install.cmake" \
    -o -name "Makefile" | xargs rm -rf ; \
)
rm -rf ${BUILD_DIR}
mkdir -p ${BUILD_DIR}
NOW_DATE=$(date '+%Y%m%d_%H%M%S')
LOG_FILE=${BUILD_DIR}/${BUILD_DIR}.build.${NOW_DATE}.log
cmd mkdir -p "${BUILD_DIR}" > ${LOG_FILE}
cmd cmake -S ${CMAKE_DIR} -B ${BUILD_DIR} \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="" \
    -DCMAKE_INSTALL_LIBDIR=lib \
    -DCMAKE_INSTALL_INCLUDEDIR=include \
    -DBUILD_SHARED_LIBS=OFF \
    -DCMAKE_POSITION_INDEPENDENT_CODE=ON \
    >> ${LOG_FILE} \
    || exit $?
cmd cmake --build ${BUILD_DIR} -j$(nproc) >> ${LOG_FILE} \
    || exit $?

#
# install to DESTDIR
#
DESTDIR=${selfdir}
cmd echo "DESTDIR=${DESTDIR}" >> ${LOG_FILE}
export DESTDIR="${DESTDIR}";
#cmd cmake --install ${BUILD_DIR} --prefix "/" >> ${LOG_FILE}
cmd cmake --install ${BUILD_DIR} >> ${LOG_FILE}
echo "LOG_FILE=${LOG_FILE}"

