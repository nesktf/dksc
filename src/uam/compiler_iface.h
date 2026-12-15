/* dksc: modified from upstream UAM/Mesa; see third_party/uam/README.dksc.md. */
#pragma once

#include <stdint.h>
#include <stddef.h>
#include <vector>

#include "tgsi/tgsi_text.h"
#include "tgsi/tgsi_dump.h"

#include "codegen/nv50_ir_driver.h"

#include "glsl_frontend.h"

#include "nv_attributes.h"
#include "nv_shader_header.h"
#include "dksh.h"

class DekoCompiler
{
	pipeline_stage m_stage;
	glsl_context* m_context;
	GlslDiagnosticFunc m_diagnosticFunc;
	void* m_diagnosticUserdata;
	GlslPostLinkFunc m_postLinkFunc;
	void* m_postLinkUserdata;
	glsl_program m_glsl;
	const struct tgsi_token* m_tgsi;
	unsigned int m_tgsiNumTokens;
	nv50_ir_prog_info m_info;
	void* m_code;
	uint32_t m_codeSize;
	void* m_data;
	uint32_t m_dataSize;

	NvShaderHeader m_nvsh;
	DkshProgramHeader m_dkph;

	void report_warning(const char* message);
	void report_error(const char* message);
	void RetrieveAndPadCode();
	void GenerateHeaders();

public:
	DekoCompiler(pipeline_stage stage, glsl_context* context, GlslDiagnosticFunc diagnosticFunc,
		void* diagnosticUserdata, int optLevel = 3, GlslPostLinkFunc postLinkFunc = nullptr,
		void* postLinkUserdata = nullptr);
	~DekoCompiler();

	bool CompileGlsl(const char* glsl);
	bool BuildDksh(std::vector<uint8_t>& out) const;

	// Internal accessors used by dksc's reflection/metadata extraction.  The
	// returned program and backend data are valid until this object is
	// destroyed.
	glsl_program GetProgram() const { return m_glsl; }
	const nv50_ir_prog_info& GetProgramInfo() const { return m_info; }
	const DkshProgramHeader& GetDkshProgramHeader() const { return m_dkph; }
};
