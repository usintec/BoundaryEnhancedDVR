#include "NiftiLoader.h"

#include <nifti1_io.h>
#include <stdexcept>
#include <iostream>

NiftiVolume
NiftiLoader::load(
    const std::string &path,
    bool normalize)
{
    std::cout
        << "Loading NIfTI: "
        << path
        << std::endl;

    nifti_image *image =
        nifti_image_read(
            path.c_str(),
            1);

    if (!image)
    {
        std::cerr
            << "Failed to load: "
            << path
            << std::endl;

        return {};
    }
    std::cout
        << "Datatype: "
        << image->datatype
        << std::endl;

    std::cout
        << "Bytes Per Voxel: "
        << image->nbyper
        << std::endl;

    std::cout
        << "Dimensions: "
        << image->nx << " "
        << image->ny << " "
        << image->nz
        << std::endl;
    std::cout
        << "Data Pointer: "
        << image->data
        << std::endl;
    NiftiVolume volume;

    volume.width =
        image->nx;

    volume.height =
        image->ny;

    volume.depth =
        image->nz;

    size_t voxelCount =
        volume.width *
        volume.height *
        volume.depth;

    volume.voxels.resize(
        voxelCount);

    float minVal = 1e9f;
    float maxVal = -1e9f;

    switch (image->datatype)
    {
    case DT_UINT8:
    {
        uint8_t *src =
            static_cast<uint8_t *>(
                image->data);

        for (size_t i = 0; i < voxelCount; i++)
        {
            float v =
                static_cast<float>(
                    src[i]);

            minVal =
                std::min(
                    minVal,
                    v);

            maxVal =
                std::max(
                    maxVal,
                    v);

            volume.voxels[i] = v;
        }
        std::cout
            << "Seg Min: "
            << minVal
            << std::endl;

        std::cout
            << "Seg Max: "
            << maxVal
            << std::endl;
        break;
    }

    case DT_INT16:
    {
        short *src =
            static_cast<short *>(
                image->data);

        for (size_t i = 0; i < voxelCount; i++)
        {
            float v =
                static_cast<float>(
                    src[i]);

            minVal =
                std::min(
                    minVal,
                    v);

            maxVal =
                std::max(
                    maxVal,
                    v);

            volume.voxels[i] = v;
        }

        break;
    }

    default:
    {
        std::cerr
            << "Unsupported datatype: "
            << image->datatype
            << std::endl;

        nifti_image_free(image);

        throw std::runtime_error(
            "Unsupported datatype");
    }
    }

    float range = maxVal - minVal;

    if (normalize)
    {
        if (range <= 0.0f)
            range = 1.0f;

        for (size_t i = 0; i < voxelCount; i++)
        {
            volume.voxels[i] =
                (volume.voxels[i] - minVal) / range;
        }
    }

    nifti_image_free(image);

    return volume;
}