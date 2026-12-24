#pragma once
#include "vector.h"
#include "com_model.h"
#include "frustum.h"
#include "gl_debug_scope.h"

// asking for errors makes the driver wait for its worker thread, so only developers pay for it
#define GL_CheckForErrors() ((developer_level > 0) ? GL_CheckForErrorsInternal((__FUNCTION__), (__LINE__)) : (void)0)

//
// gl_debug.cpp
//
void GL_CheckForErrorsInternal(const char *filename, int line);
void DBG_PrintVertexVBOSizes();
void DBG_DrawLightFrustum();
void DBG_DrawGlassScissors();
void DrawLightProbes();
void R_ShowLightMaps();
void R_RenderLightProbeInternal(const Vector &origin, const Vector lightCube[]);
void DrawWirePoly(msurface_t *surf);
void DrawTangentSpaces();
void DrawWireFrame();
void DrawViewLeaf();
void DrawCubeMaps();
