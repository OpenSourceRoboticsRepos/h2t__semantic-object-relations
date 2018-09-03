# - Try to find BFL
# Once done this will define
#
#  BFL_FOUND - BFL found
#  BFL_INCLUDE_DIR - the BFL include directory
#  BFL_LIBRARIES - BFL library
#

FIND_PATH(BFL_INCLUDE_DIR NAMES bfl/pdf/pdf.h
  PATHS
  $ENV{BFL_DIR}/include/
  ${BFL_DIR}/include/
  ENV CPATH
  NO_DEFAULT_PATH
)


FIND_LIBRARY(BFL_LIBRARIES NAMES liborocos-bfl.so
  PATHS
  $ENV{BFL_DIR}/lib
  ${BFL_DIR}/lib
  ENV LD_LIBRARY_PATH
  NO_DEFAULT_PATH
)

include(FindPackageHandleStandardArgs)
# handle the QUIETLY and REQUIRED arguments and set OODL_YOUBOT_FOUND to TRUE
# if all listed variables are TRUE
find_package_handle_standard_args(BFL DEFAULT_MSG
                                  BFL_LIBRARIES BFL_INCLUDE_DIR)

set(BFL_FOUND ${BFL_FOUND}) # CMake UPPERCASE-FUNTIME!

#message( "BFL_FOUND:" ${BFL_FOUND})
#message( "BFL_FOUND:" ${BFL_FOUND})
#message( "BFL_LIBRARIES:" ${BFL_LIBRARIES})
#message( "BFL_INCLUDE_DIR:" ${BFL_INCLUDE_DIR})

# show the BFL_INCLUDE_DIR and BFL_LIBRARY_DIR variables only in the advanced view
MARK_AS_ADVANCED(BFL_INCLUDE_DIR BFL_LIBRARIES)
