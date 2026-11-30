package com.revierhub.app;

import android.app.Activity;
import android.graphics.Insets;
import android.view.View;
import android.view.WindowInsets;

import org.qtproject.qt.android.QtNative;

public final class WindowInsetsProvider {
    private WindowInsetsProvider() {
    }

    private static int inset(int side) {
        Activity activity = QtNative.activity();
        if (activity == null) {
            return 0;
        }

        View decorView = activity.getWindow().getDecorView();
        WindowInsets windowInsets = decorView.getRootWindowInsets();
        if (windowInsets == null) {
            return 0;
        }

        Insets navigationBar = windowInsets.getInsetsIgnoringVisibility(
            WindowInsets.Type.navigationBars());
        float density = activity.getResources().getDisplayMetrics().density;
        int pixels;
        switch (side) {
        case 0:
            pixels = navigationBar.left;
            break;
        case 1:
            pixels = 0;
            break;
        case 2:
            pixels = navigationBar.right;
            break;
        default:
            pixels = navigationBar.bottom;
            break;
        }
        return Math.round(pixels / density);
    }

    public static int left() {
        return inset(0);
    }

    public static int top() {
        return inset(1);
    }

    public static int right() {
        return inset(2);
    }

    public static int bottom() {
        return inset(3);
    }
}
