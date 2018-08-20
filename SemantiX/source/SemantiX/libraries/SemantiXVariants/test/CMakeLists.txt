
# Libs required for the tests
SET(LIBS ${LIBS} ArmarXCore SemantiXVariants)
 
armarx_add_test(ShapeVariantsTest ShapeVariantsTest.cpp "${LIBS}")
armarx_add_test(SupportGraphVariantsTest SupportGraphVariantTest.cpp "${LIBS}")
