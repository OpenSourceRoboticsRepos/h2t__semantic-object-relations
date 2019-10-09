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
 * @package    SemantiX::ArmarXObjects::SupportGraphExtractor
 * @author     Rainer Kartmann ( rainer dot kartmann at kit dot edu )
 * @date       2019
 * @copyright  http://www.gnu.org/licenses/gpl-2.0.txt
 *             GNU General Public License
 */

#include "SupportGraphExtractor.h"


namespace semantix
{
    SupportGraphExtractorPropertyDefinitions::SupportGraphExtractorPropertyDefinitions(std::string prefix) :
        armarx::ComponentPropertyDefinitions(prefix)
    {
        //defineRequiredProperty<std::string>("PropertyName", "Description");
        //defineOptionalProperty<std::string>("PropertyName", "DefaultValue", "Description");

        defineOptionalProperty<std::string>("DebugObserverName", "DebugObserver", "Name of the topic the DebugObserver listens on");

        defineOptionalProperty<std::string>("ShapesTopicName", "Shapes", "Name of the proxy to be used");
    }


    std::string SupportGraphExtractor::getDefaultName() const
    {
        return "SupportGraphExtractor";
    }

    void SupportGraphExtractor::reportShapes(const armarx::TimedShapeBaseList& shapes, const Ice::Current&)
    {

    }


    void SupportGraphExtractor::onInitComponent()
    {
        // Register offered topices and used proxies here.
        offeringTopicFromProperty("DebugObserverName");
        debugDrawer.offeringTopic(*this);

        // Using a proxy will cause the component to wait until the proxy is available.
        // usingProxyFromProperty("MyProxyName");
    }


    void SupportGraphExtractor::onConnectComponent()
    {
        // Get topics and proxies here. Pass the *InterfacePrx type as template argument.
        getTopicFromProperty(debugObserver, "DebugObserverName");
        debugDrawer.getTopic(*this);

        // getProxyFromProperty<MyProxyInterfacePrx>("MyProxyName");
    }


    void SupportGraphExtractor::onDisconnectComponent()
    {

    }


    void SupportGraphExtractor::onExitComponent()
    {

    }




    armarx::PropertyDefinitionsPtr SupportGraphExtractor::createPropertyDefinitions()
    {
        return armarx::PropertyDefinitionsPtr(new SupportGraphExtractorPropertyDefinitions(
                getConfigIdentifier()));
    }
}
