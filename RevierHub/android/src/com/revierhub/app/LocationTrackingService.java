package com.revierhub.app;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.Service;
import android.content.Context;
import android.content.Intent;
import android.content.SharedPreferences;
import android.location.Location;
import android.location.LocationListener;
import android.location.LocationManager;
import android.database.Cursor;
import android.database.sqlite.SQLiteDatabase;
import android.database.sqlite.SQLiteException;
import android.os.Build;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.IBinder;
import android.util.Log;

import androidx.core.content.ContextCompat;

import java.io.File;
import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;

public class LocationTrackingService extends Service implements LocationListener {
    private static final String CHANNEL_ID = "location_tracking";
    private static final int NOTIFICATION_ID = 1;
    private static final String STATE_PREFERENCES = "location_state";
    private static final String KEY_LATITUDE = "latitude";
    private static final String KEY_LONGITUDE = "longitude";
    private static final String KEY_ALTITUDE = "altitude";
    private static final String KEY_ACCURACY = "accuracy";
    private static final String KEY_HAS_FIX = "has_fix";
    private static final String KEY_HAS_GPS_LOCK = "has_gps_lock";
    private static final String KEY_ACCURATE_FIXES = "accurate_fixes";
    private static final String KEY_ACTIVE_SESSION_ID = "active_session_id";
    private static final double MAXIMUM_GPS_LOCK_ACCURACY_METERS = 25.0;
    private static final double MAXIMUM_TRAIL_POINT_ACCURACY_METERS = 15.0;
    private static final int REQUIRED_INITIAL_ACCURATE_FIXES = 3;
    private static final float MINIMUM_TRAIL_MOVEMENT_METERS = 10.0f;
    private static final long MAXIMUM_STATIONARY_INTERVAL_SECONDS = 120L;

    private LocationManager locationManager;
    private SharedPreferences statePreferences;
    private SQLiteDatabase database;
    private int currentSessionId = -1;
    private long lastRecordedPointSeconds = -1;
    private double lastRecordedLatitude = Double.NaN;
    private double lastRecordedLongitude = Double.NaN;
    private HandlerThread locationThread;
    private Handler locationHandler;

    public static void start(Context context) {
        Intent intent = new Intent(context, LocationTrackingService.class);
        ContextCompat.startForegroundService(context, intent);
    }

    public static void stop(Context context) {
        context.stopService(new Intent(context, LocationTrackingService.class));
    }

    public static boolean hasFix(Context context) {
        return context.getSharedPreferences(STATE_PREFERENCES, MODE_PRIVATE)
            .getBoolean(KEY_HAS_FIX, false);
    }

    public static double latitude(Context context) {
        return context.getSharedPreferences(STATE_PREFERENCES, MODE_PRIVATE)
            .getFloat(KEY_LATITUDE, Float.NaN);
    }

    public static double longitude(Context context) {
        return context.getSharedPreferences(STATE_PREFERENCES, MODE_PRIVATE)
            .getFloat(KEY_LONGITUDE, Float.NaN);
    }

    public static double altitude(Context context) {
        return context.getSharedPreferences(STATE_PREFERENCES, MODE_PRIVATE)
            .getFloat(KEY_ALTITUDE, Float.NaN);
    }

    public static double accuracy(Context context) {
        return context.getSharedPreferences(STATE_PREFERENCES, MODE_PRIVATE)
            .getFloat(KEY_ACCURACY, Float.NaN);
    }

    public static boolean hasGpsLock(Context context) {
        return context.getSharedPreferences(STATE_PREFERENCES, MODE_PRIVATE)
            .getBoolean(KEY_HAS_GPS_LOCK, false);
    }

    public static int sessionId(Context context) {
        return context.getSharedPreferences(STATE_PREFERENCES, MODE_PRIVATE)
            .getInt(KEY_ACTIVE_SESSION_ID, -1);
    }

    @Override
    public void onCreate() {
        super.onCreate();
        createNotificationChannel();
        startForeground(NOTIFICATION_ID, createNotification());

        statePreferences = getSharedPreferences(STATE_PREFERENCES, MODE_PRIVATE);
        database = SQLiteDatabase.openOrCreateDatabase(
            new File(getFilesDir(), "revierhub.db"),
            null);
        database.setForeignKeyConstraintsEnabled(true);
        applyDatabaseMigrations();
        locationManager = (LocationManager) getSystemService(LOCATION_SERVICE);
        OrientationProvider.start(this);
        locationThread = new HandlerThread("RevierHubLocation");
        locationThread.start();
        locationHandler = new Handler(locationThread.getLooper());
        requestLocationUpdates();
    }

    @Override
    public int onStartCommand(Intent intent, int flags, int startId) {
        requestLocationUpdates();
        return START_NOT_STICKY;
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }

    @Override
    public void onTaskRemoved(Intent rootIntent) {
        stopSelf();
        super.onTaskRemoved(rootIntent);
    }

    private void requestLocationUpdates() {
        if (locationManager == null) {
            Log.e("RevierHub", "Location manager is unavailable");
            return;
        }

        try {
            if (locationManager.isProviderEnabled(LocationManager.GPS_PROVIDER)) {
                locationManager.requestLocationUpdates(
                    LocationManager.GPS_PROVIDER,
                    1000L,
                    0.0f,
                    this,
                    locationThread.getLooper());
            }
            if (locationManager.isProviderEnabled(LocationManager.NETWORK_PROVIDER)) {
                locationManager.requestLocationUpdates(
                    LocationManager.NETWORK_PROVIDER,
                    5000L,
                    0.0f,
                    this,
                    locationThread.getLooper());
            }
        } catch (SecurityException exception) {
            Log.e("RevierHub", "Location permission was revoked", exception);
            stopSelf();
        }
    }

    @Override
    public void onLocationChanged(Location location) {
        if (location == null) {
            return;
        }

        final float accuracy = location.hasAccuracy()
            ? location.getAccuracy()
            : Float.POSITIVE_INFINITY;
        final int accurateFixes = accuracy <= MAXIMUM_GPS_LOCK_ACCURACY_METERS
            ? Math.min(
                REQUIRED_INITIAL_ACCURATE_FIXES,
                statePreferences.getInt(KEY_ACCURATE_FIXES, 0) + 1)
            : 0;

        statePreferences.edit()
            .putFloat(KEY_LATITUDE, (float) location.getLatitude())
            .putFloat(KEY_LONGITUDE, (float) location.getLongitude())
            .putFloat(KEY_ALTITUDE, location.hasAltitude()
                ? (float) location.getAltitude() : Float.NaN)
            .putFloat(KEY_ACCURACY, accuracy)
            .putBoolean(KEY_HAS_FIX, true)
            .putInt(KEY_ACCURATE_FIXES, accurateFixes)
            .putBoolean(
                KEY_HAS_GPS_LOCK,
                statePreferences.getBoolean(KEY_HAS_GPS_LOCK, false)
                    || accurateFixes == REQUIRED_INITIAL_ACCURATE_FIXES)
            .apply();

        if (accuracy <= MAXIMUM_TRAIL_POINT_ACCURACY_METERS
            && statePreferences.getBoolean(KEY_HAS_GPS_LOCK, false)
            && ensureSessionForLocation(location)) {
            addTrailPoint(location, accuracy);
        }
    }

    @Override
    public void onProviderEnabled(String provider) {
        requestLocationUpdates();
    }

    @Override
    public void onProviderDisabled(String provider) {
    }

    @Override
    public void onStatusChanged(String provider, int status, android.os.Bundle extras) {
    }

    @Override
    public void onDestroy() {
        if (locationManager != null) {
            locationManager.removeUpdates(this);
        }
        if (locationThread != null) {
            locationThread.quitSafely();
        }
        OrientationProvider.stop();
        if (database != null) {
            database.close();
        }
        super.onDestroy();
    }

    private void applyDatabaseMigrations() {
        database.execSQL(
            "CREATE TABLE IF NOT EXISTS schema_version ("
                + "version INTEGER PRIMARY KEY)");

        int currentVersion = 0;
        try (Cursor cursor = database.rawQuery(
            "SELECT COALESCE(MAX(version), 0) FROM schema_version",
            null)) {
            if (cursor.moveToFirst()) {
                currentVersion = cursor.getInt(0);
            }
        }

        final String[] migrations = {
            "database/migrations/001_initial_schema.sql",
            "database/migrations/002_trail_point_accuracy.sql",
            "database/migrations/003_hunting_area_drafts.sql",
            "database/migrations/004_trail_density.sql",
            "database/migrations/005_trail_density_minimum_points.sql"
        };

        for (int index = currentVersion; index < migrations.length; ++index) {
            final String migration = readMigration(migrations[index]);
            database.beginTransaction();
            try {
                for (String statement : migration.split(";")) {
                    final String trimmedStatement = statement.trim();
                    if (trimmedStatement.isEmpty()) {
                        continue;
                    }

                    try {
                        database.execSQL(trimmedStatement);
                    } catch (SQLiteException exception) {
                        final String message = exception.getMessage();
                        if (message == null
                            || !message.contains("duplicate column name")) {
                            throw exception;
                        }
                    }
                }

                database.execSQL(
                    "INSERT INTO schema_version (version) VALUES (?)",
                    new Object[] { index + 1 });
                database.setTransactionSuccessful();
            } finally {
                database.endTransaction();
            }
        }
    }

    private String readMigration(String assetPath) {
        try (InputStream input = getAssets().open(assetPath);
             ByteArrayOutputStream output = new ByteArrayOutputStream()) {
            byte[] buffer = new byte[4096];
            int bytesRead;
            while ((bytesRead = input.read(buffer)) != -1) {
                output.write(buffer, 0, bytesRead);
            }
            return output.toString("UTF-8");
        } catch (IOException exception) {
            throw new IllegalStateException(
                "Failed to read database migration " + assetPath,
                exception);
        }
    }

    private void addTrailPoint(Location location, float accuracy) {
        if (currentSessionId < 0) {
            return;
        }

        final long nowSeconds = System.currentTimeMillis() / 1000L;
        if (lastRecordedPointSeconds >= 0
            && distanceToLastPoint(location) < MINIMUM_TRAIL_MOVEMENT_METERS
            && nowSeconds - lastRecordedPointSeconds
                < MAXIMUM_STATIONARY_INTERVAL_SECONDS) {
            return;
        }

        database.execSQL(
            "INSERT INTO trail_points"
                + "(session_id, lat, lon, timestamp, dwell_seconds, horizontal_accuracy)"
                + " VALUES (?, ?, ?, datetime('now'), 0, ?)",
            new Object[] {
                currentSessionId,
                location.getLatitude(),
                location.getLongitude(),
                accuracy
            });
        lastRecordedPointSeconds = nowSeconds;
        lastRecordedLatitude = location.getLatitude();
        lastRecordedLongitude = location.getLongitude();
    }

    private boolean ensureSessionForLocation(Location location) {
        if (currentSessionId < 0) {
            currentSessionId = createSession();
        }
        return currentSessionId >= 0;
    }

    private float distanceToLastPoint(Location location) {
        float[] result = new float[1];
        Location.distanceBetween(
            location.getLatitude(),
            location.getLongitude(),
            lastRecordedLatitude,
            lastRecordedLongitude,
            result);
        return result[0];
    }

    private int createSession() {
        closeOpenSessionsExcept(-1);
        database.execSQL(
            "INSERT INTO sessions (started_at) VALUES (datetime('now'))");
        try (Cursor cursor = database.rawQuery(
            "SELECT last_insert_rowid()", null)) {
            if (!cursor.moveToFirst())
                return -1;

            final int sessionId = cursor.getInt(0);
            currentSessionId = sessionId;
            lastRecordedPointSeconds = -1;
            lastRecordedLatitude = Double.NaN;
            lastRecordedLongitude = Double.NaN;
            saveActiveSessionId(sessionId);
            return sessionId;
        }
    }

    private void closeOpenSessionsExcept(int sessionId) {
        if (sessionId < 0) {
            database.execSQL(
                "UPDATE sessions SET ended_at = datetime('now')"
                    + " WHERE ended_at IS NULL");
            return;
        }

        database.execSQL(
            "UPDATE sessions SET ended_at = datetime('now')"
                + " WHERE ended_at IS NULL AND id != ?",
            new Object[] { sessionId });
    }

    private void saveActiveSessionId(int sessionId) {
        statePreferences.edit()
            .putInt(KEY_ACTIVE_SESSION_ID, sessionId)
            .apply();
    }

    private void createNotificationChannel() {
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.O) {
            return;
        }

        NotificationChannel channel = new NotificationChannel(
            CHANNEL_ID,
            "Location tracking",
            NotificationManager.IMPORTANCE_LOW);
        channel.setDescription("Keeps trail recording active while RevierHub is in the background.");

        NotificationManager notificationManager =
            getSystemService(NotificationManager.class);
        notificationManager.createNotificationChannel(channel);
    }

    private Notification createNotification() {
        return new Notification.Builder(this, CHANNEL_ID)
            .setContentTitle("RevierHub is recording your trail")
            .setContentText("Location tracking remains active in the background.")
            .setSmallIcon(android.R.drawable.ic_menu_mylocation)
            .setOngoing(true)
            .build();
    }
}
