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
 * @package    SemantiX::ArmarXObjects::SemanticObjectRelationsMemory
 * @author     Rainer Kartmann ( rainer dot kartmann at kit dot edu )
 * @date       2019
 * @copyright  http://www.gnu.org/licenses/gpl-2.0.txt
 *             GNU General Public License
 */

#include "SemanticObjectRelationsMemory.h"

#include <SemanticObjectRelations/Visualization/Visualizer.h>

#include <SemantiX/libraries/SemantiXHooks/SemantiXHooks.h>
#include <SemantiX/libraries/SemantiXVariants/ShapeVariants.h>


namespace armarx
{
    SemanticObjectRelationsMemoryPropertyDefinitions::SemanticObjectRelationsMemoryPropertyDefinitions(std::string prefix) :
        armarx::ComponentPropertyDefinitions(prefix)
    {
        defineOptionalProperty<std::string>("ice.DebugObserverName", "DebugObserver",
                                            "Name of the topic the DebugObserver listens on");

        defineOptionalProperty<std::string>("ice.ShapeTopicName", "ShapeUpdates",
                                            "Topic where shapes are published.");

        defineOptionalProperty<bool>("report.VisualizeShapes", false,
                                     "Enable/disable visualization.");
        defineOptionalProperty<int>("report.PeriodicTime", 250,
                                    "Periodic time of visualization in ms.");
    }


    std::string SemanticObjectRelationsMemory::getDefaultName() const
    {
        return "SemanticObjectRelationsMemory";
    }


    void SemanticObjectRelationsMemory::onInitComponent()
    {
        offeringTopicFromProperty("ice.DebugObserverName");
        debugDrawer.offeringTopic(*this);  // Calls this->offeringTopic().
        usingTopicFromProperty("ice.ShapeTopicName");
    }


    void SemanticObjectRelationsMemory::onConnectComponent()
    {
        getTopicFromProperty(debugObserver, "ice.DebugObserverName");
        debugDrawer.getTopic(*this);  // Calls this->getTopic().

        ArmarXVisualizer::setAsImplementation(debugDrawer);
        ArmarXVisualizer::setMinimumVisuLevel(semrel::VisuLevel::USER);

        const int reportPeriodicTime = getProperty<int>("report.PeriodicTime");
        reportTask = new SimplePeriodicTask<>([this]() { reportLatest(); }, reportPeriodicTime);
        reportTask->start();
    }


    void SemanticObjectRelationsMemory::onDisconnectComponent()
    {
    }


    void SemanticObjectRelationsMemory::onExitComponent()
    {
    }



    void SemanticObjectRelationsMemory::reportShapes(const TimedShapeBaseList& shapes, const Ice::Current&)
    {
        std::scoped_lock lock(shapesHistoryMutex);
        shapesHistory.insert(IceUtil::Time::microSeconds(shapes.timestampMicroseconds),
                             defrost(shapes.shapes));
    }

    TimedShapeBaseList SemanticObjectRelationsMemory::getLatestShapes(const Ice::Current&)
    {
        std::scoped_lock lock(shapesHistoryMutex);
        const auto& latest = shapesHistory.getLatest();
        return { latest.time.toMicroSeconds(), frost(latest.value) };
    }


    void SemanticObjectRelationsMemory::reportLatest()
    {
        std::scoped_lock lock(shapesHistoryMutex);
        if (!shapesHistory.empty())
        {
            const semrel::ShapeList& shapes = shapesHistory.getLatestValue();

            debugObserver->setDebugChannel(
                        getName(), {
                            { "Number of Shapes", new Variant(static_cast<int>(shapes.size())) },
                        });

            if (getProperty<bool>("report.VisualizeShapes"))
            {
                semrel::Visualizer visualizer("Shapes");
                visualizer.drawShapeList(semrel::VisuLevel::USER, shapes);
            }
        }
    }


    armarx::PropertyDefinitionsPtr SemanticObjectRelationsMemory::createPropertyDefinitions()
    {
        return armarx::PropertyDefinitionsPtr(new SemanticObjectRelationsMemoryPropertyDefinitions(
                                                  getConfigIdentifier()));
    }

}
