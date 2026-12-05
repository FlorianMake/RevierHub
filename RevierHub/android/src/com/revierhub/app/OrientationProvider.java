package com.revierhub.app;

import android.content.Context;
import android.content.SharedPreferences;
import android.hardware.Sensor;
import android.hardware.SensorEvent;
import android.hardware.SensorEventListener;
import android.hardware.SensorManager;

public final class OrientationProvider implements SensorEventListener {
    private static final String STATE_PREFERENCES = "location_state";
    private static final String KEY_HEADING = "heading";

    private static OrientationProvider instance;

    private final SensorManager sensorManager;
    private final Sensor rotationSensor;
    private final SharedPreferences statePreferences;

    private OrientationProvider(Context context) {
        sensorManager = (SensorManager) context.getSystemService(Context.SENSOR_SERVICE);
        rotationSensor = sensorManager.getDefaultSensor(Sensor.TYPE_ROTATION_VECTOR);
        statePreferences = context.getSharedPreferences(STATE_PREFERENCES, Context.MODE_PRIVATE);
    }

    public static void start(Context context) {
        if (instance != null) {
            return;
        }

        instance = new OrientationProvider(context.getApplicationContext());
        if (instance.rotationSensor != null) {
            instance.sensorManager.registerListener(
                instance,
                instance.rotationSensor,
                SensorManager.SENSOR_DELAY_UI);
        }
    }

    public static void stop() {
        if (instance == null) {
            return;
        }

        instance.sensorManager.unregisterListener(instance);
        instance = null;
    }

    public static double heading(Context context) {
        return context.getSharedPreferences(STATE_PREFERENCES, Context.MODE_PRIVATE)
            .getFloat(KEY_HEADING, Float.NaN);
    }

    @Override
    public void onSensorChanged(SensorEvent event) {
        float[] rotationMatrix = new float[9];
        float[] orientation = new float[3];
        SensorManager.getRotationMatrixFromVector(rotationMatrix, event.values);
        SensorManager.getOrientation(rotationMatrix, orientation);

        double heading = Math.toDegrees(orientation[0]);
        if (heading < 0) {
            heading += 360;
        }
        statePreferences.edit().putFloat(KEY_HEADING, (float) heading).apply();
    }

    @Override
    public void onAccuracyChanged(Sensor sensor, int accuracy) {
    }
}
