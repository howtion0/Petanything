/*
 * Purism Core compatibility shim for Cubism Native Framework.
 *
 * Framework/src/Live2DCubismCore.hpp includes this file inside
 * namespace Live2D::Cubism::Core.  Keep PurismCore.h from including
 * system integer headers in that namespace.
 */

#ifndef LIVE2D_CUBISM_CORE_H
#define LIVE2D_CUBISM_CORE_H

#ifndef PSM_HAS_STDINT
#define PSM_HAS_STDINT 0
#endif

#include "PurismCore.h"

#endif
