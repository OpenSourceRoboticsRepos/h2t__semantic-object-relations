/*
 * This file is part of ArmarX.
 *
 * ArmarX is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License version 2 as
 * published by the Free Software Foundation.
 *
 * ArmarX is distributed in the hope that it will be useful, but
 * WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <http://www.gnu.org/licenses/>.
 *
 * @package    SemantiX::ArmarXObjects::SupportAnalyzer
 * @author     Rainer Kartmann ( rainer dot kartmann at student dot kit dot edu )
 * @date       2018
 * @copyright  http://www.gnu.org/licenses/gpl-2.0.txt
 *             GNU General Public License
 */

#pragma once

#include <RobotAPI/libraries/core/remoterobot/RemoteRobot.h>

#include <ArmarXCore/core/Component.h>
#include <RobotAPI/interface/core/RobotState.h>

#include <SemanticObjectRelations/SupportAnalysis/SupportAnalysis.h>

#include <SemantiX/interface/SupportAnalyzer.h>


namespace armarx
{
    /**
     * @class SupportAnalyzerPropertyDefinitions
     * @brief
     */
    class SupportAnalyzerPropertyDefinitions :
        public armarx::ComponentPropertyDefinitions
    {
    public:
        SupportAnalyzerPropertyDefinitions(std::string prefix):
            armarx::ComponentPropertyDefinitions(prefix)
        {
            //defineRequiredProperty<std::string>("PropertyName", "Description");
            //defineOptionalProperty<std::string>("PropertyName", "DefaultValue", "Description");
            
            
            // PARAMETERS

            defineOptionalProperty<float>(
                "GR.ContactMargin", 10.,
                "Distance by which objects are increased for contact computation [mm].")
            .setMin(0.);

            defineOptionalProperty<float>(
                "GR.VerticalSepPlaneAngleMax", 10.,
                "Maximal angle [degree] between gravity and separating plane for \n"
                "separating plane to be considered vertical.")
            .setMin(0.);
            
            defineOptionalProperty<bool>(
                "GR.VerticalSepPlaneAssumeSupport", false,
                "If true, edges are added if the separating plane is vertical.")
            .map("true", true).map("false", false);
            
            
            defineOptionalProperty<bool>(
                "UD.enabled", true,
                "Enable or disble uncertainty detection (UD).")
            .map("true", true).map("false", false);

            defineOptionalProperty<float>(
                "UD.SupportAreaRatioMin", 0.7f,
                "Minimal support area ratio of an object to consider it safe.")
            .setMin(0.).setMax(1.);
            
            
            // TOPICS & PROXIES

            // USING

            defineOptionalProperty<std::string>(
                "RobotStateComponentName", "RobotStateComponent",
                "Name of the robot state component.");

            defineOptionalProperty<std::string>(
                "PointCloudFrameName", "Global",
                "Name of the frame of the point cloud coordinates. \nUsed to determine the gravity vector.");
            
            
            // OFFERING
            
            defineOptionalProperty<std::string>(
                "DebugDrawerTopicName", "DebugDrawerUpdates", "Name of DebugDrawer topic.");
            
            defineOptionalProperty<std::string>(
                "SupportGraphTopicName", "SupportGraphUpdates",
                "Name of the topic where the support graph shall be published.");

            
            // VISUALIZATION

            defineOptionalProperty<bool>(
                "VerboseVisualization", false,
                "True for verbose visualization, false for result-only visualization.")
            .map("true", true).map("false", false);
            
            
            
        }
    };

    /**
     * @defgroup Component-SupportAnalyzer SupportAnalyzer
     * @ingroup SemantiX-Components
     * A description of the component SupportAnalyzer.
     *
     * @class SupportAnalyzer
     * @ingroup Component-SupportAnalyzer
     * @brief Brief description of class SupportAnalyzer.
     *
     * Detailed description of class SupportAnalyzer.
     */
    class SupportAnalyzer :
        virtual public armarx::Component,
        virtual public SupportAnalyzerInterface    
    {
        
    public:
        
        /// @see armarx::ManagedIceObject::getDefaultName()
        std::string getDefaultName() const override
        {
            return "SupportAnalyzer";
        }
        
        
        // SupportAnalyzerInterface
        virtual SupportGraphBasePtr extractSupportGraph(
                const ShapeBaseListPtr& objects, 
                const ShapeIdList& safeObjectIDs,
                const Ice::Current& = Ice::emptyCurrent) override;

        
    protected:
        
        /// @see armarx::ManagedIceObject::onInitComponent()
        void onInitComponent() override;

        /// @see armarx::ManagedIceObject::onConnectComponent()
        void onConnectComponent() override;

        /// @see armarx::ManagedIceObject::onDisconnectComponent()
        void onDisconnectComponent() override;

        /// @see armarx::ManagedIceObject::onExitComponent()
        void onExitComponent() override;

        /// @see PropertyUser::createPropertyDefinitions()
        armarx::PropertyDefinitionsPtr createPropertyDefinitions() override;
        
        
    private:
        
        Eigen::Vector3f getGravity();
        
        
        /// The support analysis.
        semrel::SupportAnalysis supportAnalysis;
        
        
        // PROXIES
        
        /// The robot state component.
        RobotStateComponentInterfacePrx robotStateComponent;
        
        /// The shape listener proxy.
        SupportGraphListenerPrx supportGraphListener;

        /// The debug drawer proxy.
        DebugDrawerInterfacePrx debugDrawer;
        
        
        // OPTIONS
        
        std::string pointCloudFrameName;
        
        /// If true, enable life visualization.
        bool verboseVisualization = false;
        
    };
}
