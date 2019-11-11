
# Libs required for the tests
SET(LIBS ${LIBS} ArmarXCore ${LIB_NAME})

armarx_add_test(SemantiXHooksTest SemantiXHooksTest.cpp "${LIBS}")
