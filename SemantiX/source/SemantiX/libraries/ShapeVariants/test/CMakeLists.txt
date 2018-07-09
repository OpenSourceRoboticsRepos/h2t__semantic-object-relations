
# Libs required for the tests
SET(LIBS ${LIBS} ArmarXCore ShapeVariants)
 
armarx_add_test(ShapeVariantsTest ShapeVariantsTest.cpp "${LIBS}")