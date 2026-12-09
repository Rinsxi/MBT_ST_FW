#!/bin/sh

if [ "$#" -lt 4 ]; then
  echo "Usage: $0 \$PROJ_DIR\$ RELEATIVE_OUT_FILE_DIR \$CONFIG_NAME\$ SEMANTIC_VERSION \$EXE_DIR\$"
  exit 1
fi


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
  RELATIVE_OUT_DIR=$2
  BWCONFIG=$3
  SEMANTIC_VERSION=$4
  DOS_EXE_DIR=$5

win2unix ${DOS_PROJ_DIR} PROJ_DIR
DEBUG_OUTPUT=${PROJ_DIR}/debug.txt
(
  cd ${PROJ_DIR} 
  echo "PROJ_DIR=${PROJ_DIR}"

  win2unix ${DOS_EXE_DIR} EXE_DIR
  echo "EXE_DIR=${EXE_DIR}"
  rm -rf ${EXE_DIR}/*

#Create the directory if it is not yet there
  mkdir -p ${EXE_DIR} 
#Now clean it out in case there are stale files
  rm -rf ${EXE_DIR}/*
  echo "EXE_DIR=${EXE_DIR} created and cleaned "



# Write the version.inc as specified in EWARM
  OUTPATH=${PROJ_DIR}/${RELATIVE_OUT_DIR}
  OUTFILENAME=version.inc
  OUTFILE=${OUTPATH}/${OUTFILENAME}
# get rid of a stale file (always clean...)
  rm -rf ${OUTFILE}


#git tag V5-`date "+%Y%m%dT%H%M"` -m "V5 `date`"

# Get the RFW from the most recent commit, if available
  RFW_STR=`git log --pretty=oneline --abbrev -n 1 --no-decorate | cut -d " " -f 2 -`

  if [[ ${RFW_STR} != "RFW"* ]]
  then
    RFW_STR="RFW-?"
  fi

  echo "RFW_STR = ${RFW_STR}"


# Strip off the tag and use only 8 characters of git hash
  GIT_VERSION=`git -c core.fileMode=false describe --always --dirty=+ --abbrev=10 --long |cut -d g -f 2 -`
  echo "GIT_VERSION=${GIT_VERSION}"

  if [[ ${BWCONFIG} == "RC_"* ]];
  then
    VER_STR="BW_${BWCONFIG}-${SEMANTIC_VERSION}-${GIT_VERSION}"
  else
    VER_STR="${BWCONFIG}_${GIT_VERSION}"
  fi

  VERSION="${BWCONFIG}-${SEMANTIC_VERSION}-${GIT_VERSION}"
  echo "VERSION=${VER_STR}" 

  echo "OUTFILE=${OUTFILE}"

# Create the version file for inclusion in code
  printf "// %s\n" ${OUTFILENAME}                                                   >${OUTFILE}
  printf "// Build generated file DO NOT EDIT!\n"                                   >>${OUTFILE}
  printf "// Change version in EWARM->Tools->Configure Custom Argument Variables\n" >>${OUTFILE}
  printf "//\n"                                                                     >>${OUTFILE}
  printf "// Version BW-%s\n" ${VER_STR}                                            >>${OUTFILE}
  printf "//\n"                                                                     >>${OUTFILE}
  printf "// `git version`\n"                                                       >>${OUTFILE}
  printf "//\n"                                                                     >>${OUTFILE}
  printf "#define ${BWCONFIG}       1\n"                                            >>${OUTFILE}
  printf "#define BWCONFIG          \"%s\"\n" ${BWCONFIG}         >>${OUTFILE}
  printf "#define RFW_STR           \"%s\"\n" ${RFW_STR}          >>${OUTFILE}
  printf "#define SEMANTIC_VERSION  \"%s\"\n" ${SEMANTIC_VERSION} >>${OUTFILE}
  printf "#define GIT_VERSION       \"%s\"\n" ${GIT_VERSION}      >>${OUTFILE}
  printf "#define VER_STR           \"%s\"\n" ${VER_STR}          >>${OUTFILE}

# Put a copy of the constants.h file with annotations in the output
# directory

  C_OUTFILENAME=conBW-${VER_STR}.txt
  C_OUTFILE=${EXE_DIR}/${C_OUTFILENAME}
#
  printf "// %s\r\n" ${C_OUTFILENAME}       >${C_OUTFILE}
  printf "//\r\n"                           >>${C_OUTFILE}
  printf "// Version BW-%s\r\n" ${VER_STR}  >>${C_OUTFILE}
  printf "//\r\n"                           >>${C_OUTFILE}
  cat ../../User/include/constants.h        >>${C_OUTFILE}

# Create the firmare_checksum.json file
  CHECKSUM_BASE_NAME="firmware_checksum.json"
  CHECKSUM_FULL_PATH=${EXE_DIR}/${CHECKSUM_BASE_NAME}

# Create an empty file with a basename matching the binary name we
# want for output
  echo >"${EXE_DIR}/${VER_STR}.name"

  echo "{"                               >${CHECKSUM_FULL_PATH}
  echo "    \"commit\": \"${VER_STR}\"" >>${CHECKSUM_FULL_PATH}
  echo "}"                              >>${CHECKSUM_FULL_PATH}
    

# These are wasted in EWARM, but useful for manual debugging
  echo ${VER_STR} 
  cat $OUTFILE

) >${DEBUG_OUTPUT} 2>${DEBUG_OUTPUT}
echo Done
exit 0
