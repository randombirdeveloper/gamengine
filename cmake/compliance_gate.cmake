find_program(POWERSHELL_EXECUTABLE NAMES pwsh powershell REQUIRED)

add_custom_target(compliance_audit ALL
    COMMAND ${POWERSHELL_EXECUTABLE}
        -NoProfile
        -NonInteractive
        -ExecutionPolicy Bypass
        -File "${CMAKE_SOURCE_DIR}/.agents/skills/rule-compliance-auditor/scripts/verify_compliance.ps1"
        -WorkspaceRoot "${CMAKE_SOURCE_DIR}"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    VERBATIM
)

add_custom_target(example_isolation_audit ALL
    COMMAND ${POWERSHELL_EXECUTABLE}
        -NoProfile
        -NonInteractive
        -ExecutionPolicy Bypass
        -File "${CMAKE_SOURCE_DIR}/scripts/verify_example_isolation.ps1"
        -WorkspaceRoot "${CMAKE_SOURCE_DIR}"
    WORKING_DIRECTORY "${CMAKE_SOURCE_DIR}"
    VERBATIM
)
