#include "scene/scene_validation_report.h"
#include <stddef.h>

EngineResult scene_validation_report_init(SceneValidationReport *report)
{
    if (report == NULL) { return ENGINE_RESULT_ERR_INVALID_ARGUMENT; }
    report->error_count = SCENE_VALIDATION_COUNT_ZERO;
    report->warning_count = SCENE_VALIDATION_COUNT_ZERO;
    report->unknown_component_count = SCENE_VALIDATION_COUNT_ZERO;
    report->missing_parent_count = SCENE_VALIDATION_COUNT_ZERO;
    report->entities_processed = SCENE_VALIDATION_COUNT_ZERO;
    report->schema_version = SCENE_VALIDATION_SCHEMA_V3;
    return ENGINE_RESULT_OK;
}

void scene_validation_report_add_error(SceneValidationReport *report)
{
    if (report != NULL) { report->error_count += SCENE_VALIDATION_COUNT_ONE; }
}

void scene_validation_report_add_warning(SceneValidationReport *report)
{
    if (report != NULL) { report->warning_count += SCENE_VALIDATION_COUNT_ONE; }
}

void scene_validation_report_add_unknown_component(SceneValidationReport *report)
{
    if (report != NULL) {
        report->unknown_component_count += SCENE_VALIDATION_COUNT_ONE;
        report->warning_count += SCENE_VALIDATION_COUNT_ONE;
    }
}

void scene_validation_report_add_missing_parent(SceneValidationReport *report)
{
    if (report != NULL) {
        report->missing_parent_count += SCENE_VALIDATION_COUNT_ONE;
        report->warning_count += SCENE_VALIDATION_COUNT_ONE;
    }
}

void scene_validation_report_record_entity(SceneValidationReport *report)
{
    if (report != NULL) { report->entities_processed += SCENE_VALIDATION_COUNT_ONE; }
}

bool scene_validation_report_is_valid(const SceneValidationReport *report)
{
    return report != NULL && report->error_count == SCENE_VALIDATION_COUNT_ZERO;
}
