package com.example.smartlight;

import com.huaweicloud.sdk.core.auth.AbstractCredentials;
import com.huaweicloud.sdk.core.auth.BasicCredentials;
import com.huaweicloud.sdk.core.region.Region;
import com.huaweicloud.sdk.iotda.v5.IoTDAClient;
import com.huaweicloud.sdk.iotda.v5.model.CreateCommandRequest;
import com.huaweicloud.sdk.iotda.v5.model.CreateCommandResponse;
import com.huaweicloud.sdk.iotda.v5.model.DeviceCommandRequest;

import java.util.HashMap;
import java.util.Map;

/**
 * Sends commands to a Huawei Cloud IoTDA device through the official Java SDK.
 * All environment-specific values come from BuildConfig, which is populated
 * from the untracked local.properties file at build time.
 */
public final class CloudController {

    private static final String SERVICE_ID = "environment";

    private CloudController() {
    }

    static Map<String, Object> powerParams(String value) {
        return singleParam("value", value);
    }

    static Map<String, Object> colorParams(int r, int g, int b) {
        Map<String, Object> params = new HashMap<>();
        params.put("r", r);
        params.put("g", g);
        params.put("b", b);
        return params;
    }

    static Map<String, Object> modeParams(String mode) {
        return singleParam("mode", mode);
    }

    static Map<String, Object> timerParams(int seconds, String action) {
        Map<String, Object> params = new HashMap<>();
        params.put("time", seconds);
        params.put("action", action);
        return params;
    }

    public static void sendLightCommand(String value, Callback callback) {
        sendCommand("ON_OFF", powerParams(value), callback);
    }

    public static void sendColorCommand(int r, int g, int b, Callback callback) {
        sendCommand("SET_COLOR", colorParams(r, g, b), callback);
    }

    public static void sendModeCommand(String mode, Callback callback) {
        sendCommand("SET_MODE", modeParams(mode), callback);
    }

    public static void sendTimerCommand(int seconds, String action, Callback callback) {
        sendCommand("SET_TIMER", timerParams(seconds, action), callback);
    }

    private static Map<String, Object> singleParam(String key, Object value) {
        Map<String, Object> params = new HashMap<>();
        params.put(key, value);
        return params;
    }

    private static void sendCommand(String commandName, Map<String, Object> params, Callback callback) {
        new Thread(() -> {
            try {
                IoTDAClient client = getClient();
                CreateCommandRequest request = new CreateCommandRequest()
                        .withDeviceId(BuildConfig.IOTDA_DEVICE_ID)
                        .withBody(new DeviceCommandRequest()
                                .withServiceId(SERVICE_ID)
                                .withCommandName(commandName)
                                .withParas(params));

                CreateCommandResponse response = client.createCommand(request);
                if (callback != null) {
                    callback.onSuccess("commandId=" + response.getCommandId());
                }
            } catch (Exception error) {
                if (callback != null) {
                    callback.onFailure(describe(error));
                }
            }
        }, "iotda-command").start();
    }

    private static IoTDAClient getClient() {
        String endpoint = requireConfig("IOTDA_ENDPOINT", BuildConfig.IOTDA_ENDPOINT);
        String projectId = requireConfig("IOTDA_PROJECT_ID", BuildConfig.IOTDA_PROJECT_ID);
        String region = requireConfig("IOTDA_REGION", BuildConfig.IOTDA_REGION);

        BasicCredentials auth = new BasicCredentials()
                .withAk(requireConfig("IOTDA_AK", BuildConfig.IOTDA_AK))
                .withSk(requireConfig("IOTDA_SK", BuildConfig.IOTDA_SK))
                .withProjectId(projectId)
                .withDerivedPredicate(AbstractCredentials.DEFAULT_DERIVED_PREDICATE);

        return IoTDAClient.newBuilder()
                .withCredential(auth)
                .withEndpoint(endpoint)
                .withRegion(new Region(region, endpoint))
                .build();
    }

    private static String requireConfig(String name, String value) {
        if (value == null || value.trim().isEmpty()) {
            throw new IllegalStateException("缺少云端配置 " + name + "，请检查 local.properties");
        }
        return value.trim();
    }

    private static String describe(Exception error) {
        String message = error.getMessage();
        if (message == null || message.trim().isEmpty()) {
            return error.getClass().getSimpleName();
        }
        return message;
    }

    public interface Callback {
        void onSuccess(String message);

        void onFailure(String error);
    }
}
