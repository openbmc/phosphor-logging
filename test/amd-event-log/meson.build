test(
    'ael_info_test',
    executable(
        'ael_info_test',
        [
            'ael_info_test.cpp',
            '../../extensions/amd-event-log/src/ael_info.cpp',
            '../../extensions/amd-event-log/src/amd_afid_utils.cpp',
            lut_gen,
        ],
        include_directories: [
            include_directories('../../extensions/amd-event-log/include'),
        ],
        dependencies: [
            gtest_dep,
            phosphor_logging_dep,
            conf_h_dep,
        ],
    ),
)

test(
    'amd_redfish_projector_test',
    executable(
        'amd_redfish_projector_test',
        [
            'amd_redfish_projector_test.cpp',
            '../../extensions/amd-event-log/src/redfish/amd_redfish_projector.cpp',
            '../../extensions/amd-event-log/src/redfish/amd_redfish_utils.cpp',
        ],
        include_directories: [
            include_directories('../../extensions/amd-event-log/include'),
        ],
        dependencies: [
            gtest_dep,
        ],
    ),
)

test(
    'ael_location_test',
    executable(
        'ael_location_test',
        [
            'ael_location_test.cpp',
            '../../extensions.cpp',
            '../../extensions/amd-event-log/src/ael_location.cpp',
            '../../extensions/amd-event-log/src/ael_info.cpp',
            '../../extensions/amd-event-log/src/amd_afid_utils.cpp',
            '../../extensions/amd-event-log/src/entry_points.cpp',
            '../../extensions/amd-event-log/src/redfish/amd_redfish_projector.cpp',
            '../../extensions/amd-event-log/src/redfish/amd_redfish_utils.cpp',
            lut_gen,
        ],
        include_directories: [
            include_directories('..', '../../gen'),
            include_directories('../../extensions/amd-event-log/include'),
        ],
        dependencies: [
            gtest_dep,
            phosphor_logging_dep,
            conf_h_dep,
            log_manager_deps,
        ],
    ),
)
