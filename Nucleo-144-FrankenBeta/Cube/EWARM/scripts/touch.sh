#!/bin/sh


# win2unix dosPath resultVar
function win2unix(){
    local __resultvar=$2
    if [[ $1 == *":"* ]]; then  
# with a : in the string, it is a DOS drive path
      local line=$(sed -e 's#^[A-Z]#/&#' -e 's#:##' -e 's#\\#/#g' <<< "$1")
    else
# with no :, assume the z drive and look for \\Mac\Home and replace with /z
      local line=$(sed -e 's#\\#/#g' -e 's#//Mac/Home#/z#' <<< "$1")
    fi
    echo ${line}
    eval ${__resultvar}="'${line}'"
}
DOS_PROJ_DIR=$1
FILE=$2
EXE_DIR=$3

win2unix ${DOS_PROJ_DIR} PROJ_DIR
cd ${PROJ_DIR}

# DON'T delete these, let version.sh do the job
#cp ${FILE} ${FILE}.copy
#rm -rf ${FILE}

win2unix ${EXE_DIR} DIR
if [[ "" != "${DIR}" ]];then
    cd ${DIR}
    LOG=/dev/null
    echo \"${DIR}\" >> ${LOG}
    NAME_FILE=`echo *.name`
    echo \"${NAME_FILE}\" >> ${LOG}

    NEW_BIN=`echo ${NAME_FILE} | sed s/.name$//`
    echo \"${NEW_BIN}\" >> ${LOG}
    NEW_BIN=`echo ${NEW_BIN}.bin`
    echo \"${NEW_BIN}\" >> ${LOG}

    echo "\"*.bin ${NEW_BIN}\"" >> ${LOG}
    mv *.bin ${NEW_BIN}
fi

rm -rf ${NAME_FILE}

exit 0
