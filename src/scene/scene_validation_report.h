#ifndef SCENE_SCENE_VALIDATION_REPORT_H
#define SCENE_SCENE_VALIDATION_REPORT_H

#include <stdbool.h>
#include <stdint.h>
#include "core/compiler_attributes.h"
#include "core/engine_result.h"
#include "scene/scene_validation_report_defs.h"

typedef struct SceneValidationReport {
    uint32_t error_count;
    uint32_t warning_count;
    uint32_t unknown_component_count;
    uint32_t missing_parent_count;
    uint32_t entities_processed;
    uint32_t schema_version;
} SceneValidationReport;

ENGINE_NODISCARD EngineResult scene_validation_report_init(SceneValidationReport *report);
void scene_validation_report_add_error(SceneValidationReport *report);
void scene_validation_report_add_warning(SceneValidationReport *report);
void scene_validation_report_add_unknown_component(SceneValidationReport *report);
void scene_validation_report_add_missing_parent(SceneValidationReport *report);
void scene_validation_report_record_entity(SceneValidationReport *report);
ENGINE_NODISCARD bool scene_validation_report_is_valid(const SceneValidationReport *report);

#endif
