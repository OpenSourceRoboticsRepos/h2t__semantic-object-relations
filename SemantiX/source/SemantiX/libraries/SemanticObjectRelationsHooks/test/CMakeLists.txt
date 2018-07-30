
# Libs required for the tests
SET(LIBS ${LIBS} ArmarXCore SemanticObjectRelationsHooks)
 
armarx_add_test(SemanticObjectRelationsHooksTest SemanticObjectRelationsHooksTest.cpp "${LIBS}")