#pragma once

#include <SemanticObjectRelations/Shapes/Box.h>
#include <SemanticObjectRelations/ShapeExtraction/VisualizerInterface.h>
#include <SemanticObjectRelations/ShapeExtraction/util/Histogram.h>


namespace semrel
{

    /**
     * @brief Offers subroutines for RANSAC box fitting.
     */
    class BoxFitter
    {

    public:

        /// Constructor.
        BoxFitter(float outlierRate = 0.0);

        
        /**
         * @brief Compute box axes from the given MSS.
         * @return box axes hypothesis
         *  or zero matrix if point 4 or 5 is coplanar with points 1, 2 and 3
         * @throws std::invalid_argument If mss does not contain at least getMssSize() points.
         */
        Eigen::Matrix3f fitBoxAxesToMSS(const std::vector<Eigen::Vector3f>& mss);

        /**
         * @brief Compute the three visible planes from the given axes and the
         * point cloud.
         * @param axes as computed by fitBoxAxesToMSS()
         */
        std::vector<Eigen::Hyperplane3f> computeVisiblePlanes(
                const Eigen::Matrix3f& axes, const std::vector<Eigen::Vector3f>& points);

        /**
         * @brief Compute the final box hypothesis from the visible planes.
         * The given vectors may be reordered.
         * 
         * @param visiblePlanes The three visible planes as computed by computeVisiblePlanes().
         * @param inliers The inliers of each plane (size 3).
         * @return the box hypothesis
         */
        BoxPtr computeBox(std::vector<Eigen::Hyperplane3f>& visiblePlanes,
                          std::vector<std::vector<Eigen::Vector3f>>& planeInliers);

        
        /// Returns the MSS size.
        int getMssSize() const;
        
    private:
        
        /// Shortcut for ShapeExtraction::visu().
        static ShapeExtractionVisualizerInterface& visu();
        
        /// The number of points in the minimal sample set.
        static const int MSS_SIZE = 5;

        
        /// Compute the line parameter of vector when projected onto line.
        static float lineProjectionParameter(const Eigen::ParametrizedLine3f& line,
                                             const Eigen::Vector3f& vector);
        
        
        void sortByNumberOfInliers(std::vector<Eigen::Hyperplane3f>& visiblePlanes,
                                   std::vector<std::vector<Eigen::Vector3f> >& planeInliers);

        std::pair<float, Eigen::Vector3f> computeDimAndNormal(
            float minT, float maxT,
            const Eigen::ParametrizedLine3f& line,
            const Eigen::ParametrizedLine3f& line12,
            const Eigen::Hyperplane3f& plane);

        void dumpHistogram(const Histogram& histo, const std::string& name);

        
        
        /// The outlier rate.
        float outlierRate = 0;
        
        
    };
}
