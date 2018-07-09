
# Libs required for the tests
SET(LIBS ${LIBS} ArmarXCore ShapeExtractor)
 
armarx_add_test(ShapeExtractorTest ShapeExtractorTest.cpp "${LIBS}")