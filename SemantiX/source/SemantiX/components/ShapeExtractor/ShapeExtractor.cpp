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
 * @package    SemantiX::ArmarXObjects::ShapeExtractor
 * @author     Rainer Kartmann ( rainer dot kartmann at student dot kit dot edu )
 * @date       2018
 * @copyright  http://www.gnu.org/licenses/gpl-2.0.txt
 *             GNU General Public License
 */

#include "ShapeExtractor.h"


using namespace armarx;


void ShapeExtractor::onInitComponent()
{

}


void ShapeExtractor::onConnectComponent()
{

}


void ShapeExtractor::onDisconnectComponent()
{

}


void ShapeExtractor::onExitComponent()
{

}

armarx::PropertyDefinitionsPtr ShapeExtractor::createPropertyDefinitions()
{
    return armarx::PropertyDefinitionsPtr(new ShapeExtractorPropertyDefinitions(
                                      getConfigIdentifier()));
}

