package android.view;

import android.graphics.Region;

/** Compile-time stub: these members are @hide in public android.jar. */
public class ViewTreeObserver {
    public static final class InternalInsetsInfo {
        public static final int TOUCHABLE_INSETS_FRAME = 0;
        public static final int TOUCHABLE_INSETS_CONTENT = 1;
        public static final int TOUCHABLE_INSETS_VISIBLE = 2;
        public static final int TOUCHABLE_INSETS_REGION = 3;
        public final Region touchableRegion = new Region();
        public void setTouchableInsets(int val) {}
    }
    public interface OnComputeInternalInsetsListener {
        void onComputeInternalInsets(InternalInsetsInfo info);
    }
    public void addOnComputeInternalInsetsListener(OnComputeInternalInsetsListener listener) {}
}
