
# Libs required for the tests
SET(LIBS ${LIBS} ArmarXCore SegmentFilter)
 
armarx_add_test(SegmentFilterTest SegmentFilterTest.cpp "${LIBS}")