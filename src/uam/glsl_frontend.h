/* dksc: modified from upstream UAM/Mesa; see third_party/uam/README.dksc.md. */
#pragma once
#include <stdint.h>

struct gl_shader_program;
struct tgsi_token;

typedef struct gl_shader_program* glsl_program;

enum pipeline_stage
{
	pipeline_stage_vertex,
	pipeline_stage_tess_ctrl,
	pipeline_stage_tess_eval,
	pipeline_stage_geometry,
	pipeline_stage_fragment,
	pipeline_stage_compute,
};

// Opaque per-session Mesa compiler context.  A context may only be used by one
// compilation at a time; separate contexts may compile concurrently once the
// process-wide Mesa caches have been initialized.
struct glsl_context;

enum GlslDiagnosticSeverity
{
	glsl_diagnostic_warning,
	glsl_diagnostic_error,
};

typedef void (*GlslDiagnosticFunc)(void* userdata, GlslDiagnosticSeverity severity, const char* message);

// Called after GLSL linking and the frontend's final IR passes, but before the
// linked IR is consumed by the TGSI translation.  This is the last point at
// which source-level interface variables, types and qualifiers are available.
typedef void (*GlslPostLinkFunc)(void* userdata, glsl_program program, pipeline_stage stage);

glsl_context* glsl_context_create();
void glsl_context_destroy(glsl_context* context);

glsl_program glsl_program_create(glsl_context* context, const char* source, pipeline_stage stage,
	GlslDiagnosticFunc diagnosticFunc, void* diagnosticUserdata,
	GlslPostLinkFunc postLinkFunc = nullptr, void* postLinkUserdata = nullptr);
const struct tgsi_token* glsl_program_get_tokens(glsl_program prg, unsigned int& num_tokens);
void* glsl_program_get_constant_buffer(glsl_program prg, unsigned int& out_size);
int8_t const* glsl_program_vertex_get_in_locations(glsl_program prg);
unsigned glsl_program_compute_get_shared_size(glsl_program prg);
void glsl_program_free(glsl_program prg);
