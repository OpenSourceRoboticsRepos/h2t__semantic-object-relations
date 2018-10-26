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
 * @package    SemantiX::ArmarXObjects::KinematicAnalyzer
 * @author     Fabian Paus ( fabian dot paus at kit dot edu )
 * @date       2018
 * @copyright  http://www.gnu.org/licenses/gpl-2.0.txt
 *             GNU General Public License
 */

#include "KinematicAnalyzer.h"

#include <Image/IplImageAdaptor.h>

#include <opencv2/core/core.hpp>


using namespace armarx;

const int KinematicAnalyzer::INPUT_IMAGE_COUNT;
const int KinematicAnalyzer::RESULT_IMAGE_COUNT;

// TODO: Move these methods into VisionX
static void copyCvMatToIVT(cv::Mat const& mat, CByteImage* ivt)
{
    if (mat.data)
    {
        memcpy(ivt->pixels, mat.data, ivt->width * ivt->height * ivt->bytesPerPixel);
    }
}

static void copyDepthToGrayscaleIVT(cv::Mat const& mat, CByteImage* ivt)
{
    if (mat.data)
    {
        uchar* outRow = ivt->pixels;
        int outStride = 3 * ivt->width;

        double minD, maxD;
        cv::minMaxLoc(mat, &minD, &maxD);

        float invRangeD = 1.0 / (maxD - minD);

        for (int y = 0; y < mat.rows; ++y)
        {
            float const* depthRow = mat.ptr<float>(y);
            for (int x = 0; x < mat.cols; ++x)
            {
                float depth = depthRow[x];
                float normalizedDepth = (depth - minD) * invRangeD;
                int pixelValue = std::floor(255.0f - 255.0f * normalizedDepth);

                outRow[3*x + 0] = pixelValue;
                outRow[3*x + 1] = pixelValue;
                outRow[3*x + 2] = pixelValue;
            }

            outRow += outStride;
        }
    }
}

static cv::Mat weirdArmarXToDepthInMeters(CByteImage const* input)
{
    int width = input->width;
    int height = input->height;
    cv::Mat result(height, width, CV_32FC1);

    unsigned char* inputRow = input->pixels;
    for (int y = 0; y  < height; ++y)
    {
        float* outputRow = result.ptr<float>(y);
        for (int x = 0; x < width; ++x)
        {
            // Depth is stored in mm (lower 8 bits in r, higher 8 bits g)
            int r = inputRow[x * 3 + 0];
            int g = inputRow[x * 3 + 1];
            int depthInMM = (g << 8) + r;
            outputRow[x] = depthInMM / 1000.0f;
        }

        inputRow += width * 3;
    }

    return result;
}


std::string KinematicAnalyzer::getReferenceFrame(const Ice::Current&)
{
    // TODO: Should we get this from the source image provider?
    return "Unknown";
}

visionx::StereoCalibration KinematicAnalyzer::getStereoCalibration(const Ice::Current&)
{
    // TODO: Should we get this from the source image provider?
    visionx::StereoCalibration calibration;
    return calibration;
}

bool KinematicAnalyzer::getImagesAreUndistorted(const Ice::Current&)
{
    // TODO: Should we get this from the source image provider?
    return true;
}

void KinematicAnalyzer::onInitImageProcessor()
{
    imageProviderName = getProperty<std::string>("ImageProviderName");
    usingImageProvider(imageProviderName);
}

void KinematicAnalyzer::onConnectImageProcessor()
{
    // FIXME: We have to call getImageProvider since only this method fills
    //        the necessary data structure (imageProviderInfoMap)
    // This is very unexpected since calling a getter method should not be
    // required because of its side effects...
    visionx::ImageProviderInfo info = getImageProvider(imageProviderName);
    visionx::ImageProviderInterfacePrx imageProvider = info.proxy;

    if (info.numberImages < 2)
    {
        throw LocalException() << "Expected two images but got " << info.numberImages << " images";
    }
    visionx::ImageFormatInfo format = info.imageFormat;

    int width = format.dimension.width;
    int height = format.dimension.height;
    for (int i = 0; i < INPUT_IMAGE_COUNT; ++i)
    {
        inputImages[i] = &inputImageData[i];
        inputImages[i]->Set(width, height, CByteImage::eRGB24);
    }

    int imageSize = format.dimension.width *  format.dimension.height * format.bytesPerPixel;
    int totalSize = RESULT_IMAGE_COUNT * imageSize;
    // We set the timestamp in the process() method
    resultMetaInfo = new MetaInfoSizeBase(totalSize, totalSize, 0);

    enableResultImages(RESULT_IMAGE_COUNT, format.dimension, visionx::eRgb);
    for (int i = 0; i < RESULT_IMAGE_COUNT; ++i)
    {
        resultImages[i] = &resultImageData[i];
        resultImages[i]->Set(width, height, CByteImage::eRGB24);
    }

    visionx::StereoCalibrationInterfacePrx calibration = visionx::StereoCalibrationInterfacePrx::checkedCast(imageProvider);
    if (calibration)
    {
        visionx::StereoCalibration stereoCalibration = calibration->getStereoCalibration();

        ARMARX_INFO << "Using calibration from image provider " << imageProviderName;
    }
    else
    {
        throw LocalException() << "No calibration available in image provider " << imageProviderName;
    }
}

void KinematicAnalyzer::onExitImageProcessor()
{
}

void KinematicAnalyzer::process()
{
    ARMARX_VERBOSE << "waiting for images";
    if (!waitForImages(imageProviderName))
    {
        ARMARX_WARNING << "Timeout while waiting for images";
        return;
    }

    // Get images including the metaInfo which contains the timestamp of the image to synchronize the robot clone
    ARMARX_VERBOSE << "getting images";
    armarx::MetaInfoSizeBasePtr inputMetaInfo;
    int imagesReceived = getImages(imageProviderName, inputImages, inputMetaInfo);
    if (imagesReceived < INPUT_IMAGE_COUNT)
    {
        ARMARX_WARNING << "Expected " << INPUT_IMAGE_COUNT << " but got " << imagesReceived;
        return;
    }

    // Compute results
    CByteImage* bgrImage = inputImages[0];
    CByteImage* weirdArmarXDetphImage = inputImages[1];
    cv::Mat colorImage(bgrImage->height, bgrImage->width, CV_8UC3, bgrImage->pixels);
    cv::Mat depthInMeters = weirdArmarXToDepthInMeters(weirdArmarXDetphImage);

    // Copy images to result
    copyCvMatToIVT(colorImage, resultImages[0]);
    copyDepthToGrayscaleIVT(depthInMeters, resultImages[1]);

    // The result images use the same timestamp as the input images
    resultMetaInfo->timeProvided = inputMetaInfo->timeProvided;
    provideResultImages(resultImages, resultMetaInfo);
}

armarx::PropertyDefinitionsPtr KinematicAnalyzer::createPropertyDefinitions()
{
    return armarx::PropertyDefinitionsPtr(new KinematicAnalyzerPropertyDefinitions(
                                      getConfigIdentifier()));
}

