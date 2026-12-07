#include <float.h>
#include <math.h>

float sin_integral(float a, float b, float e)
{
    if (!isfinite(a) || !isfinite(b) || !isfinite(e) || a > b || e <= 0.0f) {
        return NAN;
    }
    if (a < b && (double)b - e == b) {
        return NAN;
    }

    double sum = 0.0;
    double left = a;
    double left_value = sin(left);
    while (left < b) {
        double right = fmin(left + e, b);
        if (right == left) {
            return NAN;
        }
        double right_value = sin(right);
#ifdef USE_TRAPEZOIDS
        sum += (left_value + right_value) * (right - left) / 2.0;
#else
        sum += left_value * (right - left);
#endif
        left = right;
        left_value = right_value;
    }
    return fabs(sum) <= FLT_MAX ? (float)sum : NAN;
}

float area(float a, float b)
{
    if (!isfinite(a) || !isfinite(b) || a < 0.0f || b < 0.0f) {
        return NAN;
    }

    double result = (double)a * b;
#ifdef USE_TRAPEZOIDS
    result /= 2.0;
#endif
    return result <= FLT_MAX ? (float)result : NAN;
}
