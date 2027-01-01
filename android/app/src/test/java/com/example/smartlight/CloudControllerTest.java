package com.example.smartlight;

import org.junit.Test;

import java.util.Map;

import static org.junit.Assert.assertEquals;

public class CloudControllerTest {

    @Test
    public void powerParamsContainOnlyValue() {
        Map<String, Object> params = CloudController.powerParams("ON");

        assertEquals(1, params.size());
        assertEquals("ON", params.get("value"));
    }

    @Test
    public void colorParamsContainRgbChannels() {
        Map<String, Object> params = CloudController.colorParams(65, 39, 8);

        assertEquals(3, params.size());
        assertEquals(65, params.get("r"));
        assertEquals(39, params.get("g"));
        assertEquals(8, params.get("b"));
    }

    @Test
    public void modeParamsContainMode() {
        Map<String, Object> params = CloudController.modeParams("AUTO");

        assertEquals(1, params.size());
        assertEquals("AUTO", params.get("mode"));
    }

    @Test
    public void timerParamsContainDurationAndAction() {
        Map<String, Object> params = CloudController.timerParams(5, "OFF");

        assertEquals(2, params.size());
        assertEquals(5, params.get("time"));
        assertEquals("OFF", params.get("action"));
    }
}
