
# Libs required for the tests
SET(LIBS ${LIBS} ArmarXCore SemanticObjectRelationsMemory)

armarx_add_test(HistoryTest HistoryTest.cpp "${LIBS}")
armarx_add_test(SemanticObjectRelationsMemoryTest SemanticObjectRelationsMemoryTest.cpp "${LIBS}")
