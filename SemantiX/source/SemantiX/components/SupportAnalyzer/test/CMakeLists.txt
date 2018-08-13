
# Libs required for the tests
SET(LIBS ${LIBS} ArmarXCore SupportAnalyzer)
 
armarx_add_test(SupportAnalyzerTest SupportAnalyzerTest.cpp "${LIBS}")