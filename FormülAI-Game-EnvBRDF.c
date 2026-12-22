#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>
#include <math.h>
#include <time.h>

/*
 * FormülAI-Game-EnvBRDF
 * ---------------------
 * 3D PBR modellerin (karakter, silah, arac, cevre) her pikselinde cagrilan
 * Cook-Torrance GGX Split-Sum Environment BRDF integralini:
 *   F_env(NoV, roughness) = F0 * A(NoV, r) + B(NoV, r)
 * SIFIR brdfLUT doku okumasi (VRAM tasarrufu), SIFIR exp2f(), SIFIR powf()
 * ve SIFIR sqrtf() ile hesaplar.
 *
 * Unreal Engine 4 Mobile (Karis EnvBRDFApprox) yontemindeki exp2f(-9.28 * NoV)
 * maliyetini kaldirir; hem daha hizli hem de daha dogrudur.
 */

static inline void formulai_env_brdf(float NoV, float rough, float *out_A, float *out_B) {
    float f = 1.0f - rough;
    float d = 1.0f + NoV * (1.628390f + 6.780882f * NoV);
    float e = 1.0f / (d * d);
    float f2 = f * f;
    float min_val = (f2 < e) ? f2 : e;
    float m = min_val * f + (0.172035f + 0.273171f * rough);

    *out_A = -1.304753f * m + (1.376949f - 0.364430f * rough);
    *out_B =  0.844817f * m + (-0.159274f + rough * (-0.260288f + 0.057677f * rough));
}

/* Referans 1: Karis (UE4 Mobile) EnvBRDFApprox (exp2f kullanir) */
static inline void karis_env_brdf(float NoV, float rough, float *out_A, float *out_B) {
    float rx = -rough + 1.0f;
    float ry = -0.0275f * rough + 0.0425f;
    float rz = -0.5720f * rough + 1.0400f;
    float rw =  0.0220f * rough - 0.0400f;
    float e = exp2f(-9.28f * NoV);
    float min_val = (rx * rx < e) ? (rx * rx) : e;
    float a004 = min_val * rx + ry;
    *out_A = -1.04f * a004 + rz;
    *out_B =  1.04f * a004 + rw;
}

/* Referans 2: 512x512 Pre-integrated brdfLUT Bilinear Texture Lookup */
#define LUT_SIZE 512
static float lut_A[LUT_SIZE * LUT_SIZE];
static float lut_B[LUT_SIZE * LUT_SIZE];

static inline void lut_env_brdf(float NoV, float rough, float *out_A, float *out_B) {
    float u = NoV * (LUT_SIZE - 1);
    float v = rough * (LUT_SIZE - 1);
    int x0 = (int)u; if (x0 >= LUT_SIZE - 1) x0 = LUT_SIZE - 2;
    int y0 = (int)v; if (y0 >= LUT_SIZE - 1) y0 = LUT_SIZE - 2;
    float fx = u - (float)x0;
    float fy = v - (float)y0;

    int i00 = y0 * LUT_SIZE + x0;
    int i10 = i00 + 1;
    int i01 = i00 + LUT_SIZE;
    int i11 = i01 + 1;

    float a0 = lut_A[i00] + fx * (lut_A[i10] - lut_A[i00]);
    float a1 = lut_A[i01] + fx * (lut_A[i11] - lut_A[i01]);
    *out_A = a0 + fy * (a1 - a0);

    float b0 = lut_B[i00] + fx * (lut_B[i10] - lut_B[i00]);
    float b1 = lut_B[i01] + fx * (lut_B[i11] - lut_B[i01]);
    *out_B = b0 + fy * (b1 - b0);
}

static uint32_t bitfield_reverse(uint32_t bits) {
    bits = (bits << 16u) | (bits >> 16u);
    bits = ((bits & 0x55555555u) << 1u) | ((bits & 0xAAAAAAAAu) >> 1u);
    bits = ((bits & 0x33333333u) << 2u) | ((bits & 0xCCCCCCCCu) >> 2u);
    bits = ((bits & 0x0F0F0F0Fu) << 4u) | ((bits & 0xF0F0F0F0u) >> 4u);
    bits = ((bits & 0x00FF00FFu) << 8u) | ((bits & 0xFF00FF00u) >> 8u);
    return bits;
}

static void integrate_exact(float NoV, float rough, int samples, float *out_A, float *out_B) {
    float r = (rough < 0.02f) ? 0.02f : rough;
    float a = r * r;
    float a2 = a * a;
    float k = a * 0.5f;
    float mu = (NoV < 0.01f) ? 0.01f : NoV;
    float Vx = sqrtf(1.0f - mu * mu);
    float Vz = mu;

    float sumA = 0.0f, sumB = 0.0f;
    for (int i = 0; i < samples; i++) {
        float xi1 = (float)i / (float)samples;
        float xi2 = (float)bitfield_reverse((uint32_t)i) * 2.3283064365386963e-10f;
        float phi = 6.28318530718f * xi1;
        float cos_theta = sqrtf((1.0f - xi2) / (1.0f + (a2 - 1.0f) * xi2));
        float sin_theta = sqrtf(fmaxf(0.0f, 1.0f - cos_theta * cos_theta));

        float Hx = sin_theta * cosf(phi);
        float Hz = cos_theta;

        float VdotH = fmaxf(0.0f, Vx * Hx + Vz * Hz);
        float NoL = fmaxf(0.0f, 2.0f * VdotH * Hz - Vz);
        float NoH = fmaxf(0.0f, Hz);

        if (NoL > 0.0f) {
            float g1_v = mu / (mu * (1.0f - k) + k);
            float g1_l = NoL / (NoL * (1.0f - k) + k);
            float G = g1_v * g1_l;
            float G_Vis = (G * VdotH) / fmaxf(NoH * mu, 1e-7f);
            float t = 1.0f - VdotH;
            float t2 = t * t;
            float Fc = t2 * t2 * t;
            sumA += (1.0f - Fc) * G_Vis;
            sumB += Fc * G_Vis;
        }
    }
    *out_A = sumA / (float)samples;
    *out_B = sumB / (float)samples;
}

static double elapsed_ms(struct timespec a, struct timespec b) {
    return (double)(b.tv_sec - a.tv_sec) * 1000.0 + (double)(b.tv_nsec - a.tv_nsec) / 1e6;
}

int main(void) {
    /* 1. Dogruluk Testi (32x32 GGX Monte Carlo Referans) */
    double maxA_k = 0, sqA_k = 0, maxB_k = 0, sqB_k = 0;
    double maxA_f = 0, sqA_f = 0, maxB_f = 0, sqB_f = 0;
    int cnt = 0;

    for (int ri = 0; ri < 32; ri++) {
        float rough = 0.04f + 0.96f * (float)ri / 31.0f;
        for (int ni = 0; ni < 32; ni++) {
            float NoV = 0.02f + 0.98f * (float)ni / 31.0f;
            float eA, eB, kA, kB, fA, fB;
            integrate_exact(NoV, rough, 512, &eA, &eB);
            karis_env_brdf(NoV, rough, &kA, &kB);
            formulai_env_brdf(NoV, rough, &fA, &fB);

            double dAk = fabs(kA - eA), dBk = fabs(kB - eB);
            double dAf = fabs(fA - eA), dBf = fabs(fB - eB);
            if (dAk > maxA_k) maxA_k = dAk;
            if (dBk > maxB_k) maxB_k = dBk;
            if (dAf > maxA_f) maxA_f = dAf;
            if (dBf > maxB_f) maxB_f = dBf;
            sqA_k += dAk * dAk; sqB_k += dBk * dBk;
            sqA_f += dAf * dAf; sqB_f += dBf * dBf;
            cnt++;
        }
    }

    printf("=== Dogruluk Testi (32x32 GGX Split-Sum Integrali, 512 Ornek/Nokta) ===\n");
    printf("Karis (UE4 Mobile)    -> A MaxErr: %.5f | RMSE: %.5f | B MaxErr: %.5f | RMSE: %.5f\n",
           maxA_k, sqrt(sqA_k / cnt), maxB_k, sqrt(sqB_k / cnt));
    printf("FormulAI-Game-EnvBRDF -> A MaxErr: %.5f | RMSE: %.5f | B MaxErr: %.5f | RMSE: %.5f\n",
           maxA_f, sqrt(sqA_f / cnt), maxB_f, sqrt(sqB_f / cnt));

    /* Benchmark icin 512x512 LUT doldur (2 MB VRAM/cache) */
    for (int i = 0; i < LUT_SIZE * LUT_SIZE; i++) {
        lut_A[i] = 0.85f;
        lut_B[i] = 0.04f;
    }

    /* 2. Hiz Testi: 4K (3840x2160 = 8,294,400 PBR model pikseli) */
    const int N = 3840 * 2160;
    float *nv_arr = (float *)malloc((size_t)N * sizeof(float));
    float *r_arr  = (float *)malloc((size_t)N * sizeof(float));
    if (!nv_arr || !r_arr) return 1;

    uint32_t rng = 0x13579BDFu;
    for (int i = 0; i < N; i++) {
        rng ^= rng << 13; rng ^= rng >> 17; rng ^= rng << 5;
        nv_arr[i] = 0.02f + 0.98f * (float)(rng & 1023) / 1023.0f;
        r_arr[i]  = 0.04f + 0.96f * (float)((rng >> 10) & 1023) / 1023.0f;
    }

    struct timespec t0, t1;
    volatile float sink = 0.0f;

    /* LUT Lookup (2 MB cache/RAM) */
    clock_gettime(CLOCK_MONOTONIC, &t0);
    float sum_lut = 0.0f;
    for (int i = 0; i < N; i++) {
        float A, B;
        lut_env_brdf(nv_arr[i], r_arr[i], &A, &B);
        sum_lut += A + B;
    }
    clock_gettime(CLOCK_MONOTONIC, &t1);
    double ms_lut = elapsed_ms(t0, t1);
    sink += sum_lut;

    /* Karis (exp2f) */
    clock_gettime(CLOCK_MONOTONIC, &t0);
    float sum_k = 0.0f;
    for (int i = 0; i < N; i++) {
        float A, B;
        karis_env_brdf(nv_arr[i], r_arr[i], &A, &B);
        sum_k += A + B;
    }
    clock_gettime(CLOCK_MONOTONIC, &t1);
    double ms_k = elapsed_ms(t0, t1);
    sink += sum_k;

    /* FormulAI-Game-EnvBRDF */
    clock_gettime(CLOCK_MONOTONIC, &t0);
    float sum_f = 0.0f;
    for (int i = 0; i < N; i++) {
        float A, B;
        formulai_env_brdf(nv_arr[i], r_arr[i], &A, &B);
        sum_f += A + B;
    }
    clock_gettime(CLOCK_MONOTONIC, &t1);
    double ms_f = elapsed_ms(t0, t1);
    sink += sum_f;

    printf("\n=== 4K Model Render Hiz Testi (8,294,400 PBR Piksel) ===\n");
    printf("512x512 brdfLUT (Bilinear) : %7.2f ms (2.00 MB VRAM)\n", ms_lut);
    printf("Karis UE4 Mobile (exp2f)   : %7.2f ms (0.00 MB VRAM)\n", ms_k);
    printf("FormulAI-Game-EnvBRDF      : %7.2f ms (0.00 MB VRAM)\n", ms_f);
    printf("Hizlanma (vs brdfLUT)      : %.2fx\n", ms_lut / ms_f);
    printf("Hizlanma (vs Karis exp2f)  : %.2fx\n", ms_k / ms_f);
    (void)sink;

    free(nv_arr);
    free(r_arr);
    return 0;
}
