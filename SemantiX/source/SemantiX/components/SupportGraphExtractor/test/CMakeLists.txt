
# Libs required for the tests
SET(LIBS ${LIBS} ArmarXCore SupportGraphExtractor)
 
armarx_add_test(SupportGraphExtractorTest SupportGraphExtractorTest.cpp "${LIBS}")
