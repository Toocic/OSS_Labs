#include <windows.h>
#include <stdio.h>
#include <string.h>

void printHelp(char* argv[]) {
  printf("%s\n", argv[0]);
  printf("A program that print information about system services and drivess\n");
  printf("Author: Polyanskiy R.D. BI-31\n\n");
  printf("Usage: %s [PARAMS]\n\n", argv[0]);
  printf("Params: \n");
  printf("/?           Print this help and exit\n");
  printf("/d           Print system modules\n");
  printf("/i <STR>     Print detailed information about specific service\n");
}

const char *serviceState(DWORD state)
{
    switch (state) {
        case SERVICE_STOPPED:
            return "STOPPED";
        case SERVICE_START_PENDING:
            return "START_PENDING";
        case SERVICE_STOP_PENDING:
            return "STOP_PENDING";
        case SERVICE_RUNNING:
            return "RUNNING";
        case SERVICE_CONTINUE_PENDING:
            return "CONTINUE_PENDING";
        case SERVICE_PAUSE_PENDING:
            return "PAUSE_PENDING";
        case SERVICE_PAUSED:
            return "PAUSED";
        default:
            return "UNKNOWN";
    }
}

const char *serviceType(DWORD type)
{
    switch (type) {
        case SERVICE_WIN32_OWN_PROCESS:
            return "WIN32_OWN_PROCESS";

        case SERVICE_WIN32_SHARE_PROCESS:
            return "WIN32_SHARE_PROCESS";

        case SERVICE_KERNEL_DRIVER:
            return "KERNEL_DRIVER";

        case SERVICE_FILE_SYSTEM_DRIVER:
            return "FILE_SYSTEM_DRIVER";

        case SERVICE_RECOGNIZER_DRIVER:
            return "RECOGNIZER_DRIVER";

        default:
            return "UNKNOWN";
    }
}

const char *startType(DWORD type)
{
    switch (type) {
        case SERVICE_BOOT_START:
            return "BOOT";

        case SERVICE_SYSTEM_START:
            return "SYSTEM";

        case SERVICE_AUTO_START:
            return "AUTO";

        case SERVICE_DEMAND_START:
            return "DEMAND";

        case SERVICE_DISABLED:
            return "DISABLED";

        default:
            return "UNKNOWN";
    }
}

void listServices(DWORD serviceTypeFilter)
{
    SC_HANDLE scm = OpenSCManagerA(
        NULL,
        NULL,
        SC_MANAGER_ENUMERATE_SERVICE
    );

    if (scm == NULL) {
        printf("OpenSCManager failed: %lu\n", GetLastError());
        return;
    }

    DWORD bytesNeeded = 0;
    DWORD servicesReturned = 0;
    DWORD resumeHandle = 0;

    EnumServicesStatusExA(
        scm,
        SC_ENUM_PROCESS_INFO,
        serviceTypeFilter,
        SERVICE_STATE_ALL,
        NULL,
        0,
        &bytesNeeded,
        &servicesReturned,
        &resumeHandle,
        NULL
    );

    ENUM_SERVICE_STATUS_PROCESSA *services =
        malloc(bytesNeeded);

    if (services == NULL) {
        printf("Memory allocation failed\n");
        CloseServiceHandle(scm);
        return;
    }

    BOOL result;

    do {
        DWORD bufferSize = bytesNeeded;

        result = EnumServicesStatusExA(
            scm,
            SC_ENUM_PROCESS_INFO,
            serviceTypeFilter,
            SERVICE_STATE_ALL,
            (LPBYTE)services,
            bufferSize,
            &bytesNeeded,
            &servicesReturned,
            &resumeHandle,
            NULL
        );

        if (!result && GetLastError() != ERROR_MORE_DATA) {
            printf("EnumServicesStatusEx failed: %lu\n",
                   GetLastError());
            break;
        }

        for (DWORD i = 0; i < servicesReturned; i++) {
            printf("----------------------------------------\n");

            printf("Name:        %s\n",
                   services[i].lpServiceName);

            printf("Display name: %s\n",
                   services[i].lpDisplayName);

            printf("Status:      %s\n",
                   serviceState(
                       services[i].ServiceStatusProcess.dwCurrentState
                   ));

            printf("Type:        %s\n",
                   serviceType(
                       services[i].ServiceStatusProcess.dwServiceType
                   ));

            printf("PID:         %lu\n",
                   services[i].ServiceStatusProcess.dwProcessId);
        }
    } while (!result);

    free(services);
    CloseServiceHandle(scm);
}

void showServiceInfo(const char *serviceName)
{
    SC_HANDLE scm = OpenSCManagerA(
        NULL,
        NULL,
        SC_MANAGER_CONNECT
    );

    if (scm == NULL) {
        printf("OpenSCManager failed: %lu\n", GetLastError());
        return;
    }

    SC_HANDLE service = OpenServiceA(
        scm,
        serviceName,
        SERVICE_QUERY_CONFIG | SERVICE_QUERY_STATUS
    );

    if (service == NULL) {
        printf("OpenService failed: %lu\n", GetLastError());
        CloseServiceHandle(scm);
        return;
    }

    DWORD bytesNeeded = 0;

    QueryServiceConfigA(
        service,
        NULL,
        0,
        &bytesNeeded
    );

    QUERY_SERVICE_CONFIGA *config =
        malloc(bytesNeeded);

    if (config == NULL) {
        printf("Memory allocation failed\n");
        CloseServiceHandle(service);
        CloseServiceHandle(scm);
        return;
    }

    if (!QueryServiceConfigA(
            service,
            config,
            bytesNeeded,
            &bytesNeeded)) {

        printf("QueryServiceConfig failed: %lu\n",
               GetLastError());

        free(config);
        CloseServiceHandle(service);
        CloseServiceHandle(scm);
        return;
    }

    SERVICE_STATUS_PROCESS status;
    DWORD statusBytes;

    if (!QueryServiceStatusEx(
            service,
            SC_STATUS_PROCESS_INFO,
            (LPBYTE)&status,
            sizeof(status),
            &statusBytes)) {

        printf("QueryServiceStatusEx failed: %lu\n",
               GetLastError());

        free(config);
        CloseServiceHandle(service);
        CloseServiceHandle(scm);
        return;
    }

    printf("Service information\n");
    printf("Name:          %s\n", serviceName);
    printf("Display name:  %s\n", config->lpDisplayName);

    printf("Type:          %s\n",
           serviceType(config->dwServiceType));

    printf("Start type:    %s\n",
           startType(config->dwStartType));

    printf("Current state: %s\n",
           serviceState(status.dwCurrentState));

    printf("Process ID:    %lu\n",
           status.dwProcessId);

    printf("Binary path:   %s\n",
           config->lpBinaryPathName);

    printf("Start account: %s\n",
           config->lpServiceStartName);

    if (config->lpDependencies != NULL &&
        config->lpDependencies[0] != '\0') {

        printf("Dependencies:  %s\n",
               config->lpDependencies);
    }

    free(config);

    CloseServiceHandle(service);
    CloseServiceHandle(scm);
}

int main(int argc, char *argv[])
{
    if (argc == 1) {
        listServices(
            SERVICE_WIN32
        );

        return 0;
    }

    if (argc == 2 &&
        strcmp(argv[1], "/?") == 0) {

        printHelp(argv);
        return 0;
    }

    if (argc == 2 &&
        strcmp(argv[1], "/d") == 0) {

        listServices(
            SERVICE_DRIVER
        );

        return 0;
    }

    if (argc == 3 &&
        strcmp(argv[1], "/i") == 0) {

        showServiceInfo(argv[2]);

        return 0;
    }

    printHelp(argv[0]);

    return 1;
}

