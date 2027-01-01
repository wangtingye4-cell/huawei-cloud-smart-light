package com.example.smartlight;

import android.os.Bundle;
import android.widget.Button;
import android.widget.EditText;
import android.widget.SeekBar;
import android.widget.Switch;
import android.widget.TextView;
import android.widget.Toast;
import androidx.appcompat.app.AppCompatActivity;

public class MainActivity extends AppCompatActivity {

    private static final int MAX_TIMER_SECONDS = 86_400;

    private SeekBar seekR, seekG, seekB;
    private TextView tvR, tvG, tvB;
    private int currentR = 65, currentG = 39, currentB = 8;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        setContentView(R.layout.activity_main);

        Button btnOn = findViewById(R.id.btnTurnOn);
        Button btnOff = findViewById(R.id.btnTurnOff);
        Button btnSetColor = findViewById(R.id.btnSetColor);
        Switch switchMode = findViewById(R.id.switchMode);

        EditText etTimerSeconds = findViewById(R.id.etTimerSeconds);
        Button btnTimerOn = findViewById(R.id.btnTimerOn);
        Button btnTimerOff = findViewById(R.id.btnTimerOff);

        seekR = findViewById(R.id.seekR);
        seekG = findViewById(R.id.seekG);
        seekB = findViewById(R.id.seekB);
        tvR = findViewById(R.id.tvR);
        tvG = findViewById(R.id.tvG);
        tvB = findViewById(R.id.tvB);

        SeekBar.OnSeekBarChangeListener colorListener = new SeekBar.OnSeekBarChangeListener() {
            @Override
            public void onProgressChanged(SeekBar seekBar, int progress, boolean fromUser) {
                // 与固件一致，PWM 占空比限制在 1–99。
                currentR = Math.max(1, seekR.getProgress());
                currentG = Math.max(1, seekG.getProgress());
                currentB = Math.max(1, seekB.getProgress());
                tvR.setText("红色: " + currentR);
                tvG.setText("绿色: " + currentG);
                tvB.setText("蓝色: " + currentB);
            }

            @Override
            public void onStartTrackingTouch(SeekBar seekBar) {
            }

            @Override
            public void onStopTrackingTouch(SeekBar seekBar) {
            }
        };

        seekR.setOnSeekBarChangeListener(colorListener);
        seekG.setOnSeekBarChangeListener(colorListener);
        seekB.setOnSeekBarChangeListener(colorListener);

        btnOn.setOnClickListener(v ->
                CloudController.sendLightCommand("ON", showToastCallback("开灯指令已发送")));
        btnOff.setOnClickListener(v ->
                CloudController.sendLightCommand("OFF", showToastCallback("关灯指令已发送")));
        btnSetColor.setOnClickListener(v ->
                CloudController.sendColorCommand(currentR, currentG, currentB,
                        showToastCallback("颜色指令已发送")));

        switchMode.setOnCheckedChangeListener((buttonView, isChecked) -> {
            String mode = isChecked ? "AUTO" : "MANUAL";
            CloudController.sendModeCommand(mode, showToastCallback("模式指令已发送: " + mode));
        });

        btnTimerOn.setOnClickListener(v ->
                sendTimerCommand(etTimerSeconds, "ON", "定时开灯指令已发送"));
        btnTimerOff.setOnClickListener(v ->
                sendTimerCommand(etTimerSeconds, "OFF", "定时关灯指令已发送"));
    }

    private void sendTimerCommand(EditText input, String action, String successMessage) {
        String secondsText = input.getText().toString().trim();
        if (secondsText.isEmpty()) {
            Toast.makeText(this, "请输入秒数", Toast.LENGTH_SHORT).show();
            return;
        }

        final int seconds;
        try {
            seconds = Integer.parseInt(secondsText);
        } catch (NumberFormatException error) {
            Toast.makeText(this, "请输入有效的整数秒数", Toast.LENGTH_SHORT).show();
            return;
        }

        if (seconds <= 0 || seconds > MAX_TIMER_SECONDS) {
            Toast.makeText(this, "请输入 1–86400 之间的秒数", Toast.LENGTH_SHORT).show();
            return;
        }

        CloudController.sendTimerCommand(seconds, action, showToastCallback(successMessage));
    }

    private CloudController.Callback showToastCallback(String successMessage) {
        return new CloudController.Callback() {
            @Override
            public void onSuccess(String message) {
                runOnUiThread(() -> Toast.makeText(
                        MainActivity.this, successMessage, Toast.LENGTH_SHORT).show());
            }

            @Override
            public void onFailure(String error) {
                runOnUiThread(() -> Toast.makeText(
                        MainActivity.this, "失败: " + error, Toast.LENGTH_LONG).show());
            }
        };
    }
}
