
# Libs required for the tests
SET(LIBS ${LIBS} ArmarXCore KinematicAnalyzer)
 
armarx_add_test(KinematicAnalyzerTest KinematicAnalyzerTest.cpp "${LIBS}")