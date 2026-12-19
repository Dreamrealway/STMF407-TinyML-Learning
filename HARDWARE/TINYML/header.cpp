/* header.cc
on-device adapter, inspired from TyBox.
使用 Tensorflow lite 的 api 前向传输，用自写代码更新参数
==============================================================================*/

#include "header.h"
#include "kernel.h" // 切割下来的，可以 on-device adapt 的参数

// Tensorflow Lite api
#include <math.h>
#include "tensorflow/lite/micro/micro_common.h" // TfLiteStatus
#include "tensorflow/lite/micro/micro_log.h"
#include "tensorflow/lite/micro/kernels/mul.h"

#ifdef __cplusplus
extern "C"
{
#endif

    // tensor 1: sequential_18_1/dense_3_1/BiasAdd
    // shape: [np.int32(10)], dtype: <class 'numpy.int32'>, scale: 0.0, zero_point: 0
    const int32_t tensor_1[10] = {
        36, 361, -35, 17, 9, -201, -242, 71, 138, -84};

    // tensor 2: sequential_18_1/dense_3_1/MatMul
    // shape: [np.int32(10), np.int32(64)], dtype: <class 'numpy.int8'>, scale: 0.0, zero_point: 0
    const int8_t tensor_2[10][64] = {
        {15, -23, 27, 30, -92, 45, 27, 55, 57, -12, 61, 51, 59, -14, -3, -5, -1, -45, -40, 30, -5, 35, -52, -28, -29, -107, 76, 35, 3, -40, -103, -108, -39, 59, 67, 60, -37, 29, -59, 43, 62, -54, -4, 56, 6, -127, -40, -4, -49, -72, 15, 4, -14, 39, -34, 32, 25, -6, 47, -34, -17, -44, 55, 10},
        {8, 28, -89, -107, -38, 14, -20, 24, 5, -62, 38, 7, 78, 47, 44, -19, 70, -5, -96, -86, 38, -75, 63, 104, -54, 85, 52, -41, 13, -30, -7, 0, -68, 48, -68, -68, -9, -127, -69, 14, -56, -65, -97, -58, 53, 50, -26, -72, 10, -9, -108, 64, -95, -78, 81, 72, 87, 55, -49, 55, -37, 25, -90, 24},
        {-5, -64, -5, 13, 75, -48, 65, 29, 16, -13, -15, 4, 60, 64, -105, 45, 8, -36, 46, 40, -25, 32, -64, 45, -52, -58, -33, -52, 12, 60, -93, -55, 35, -31, 42, -11, -13, -41, -59, 83, 58, -18, -24, -11, 9, 2, 49, -56, -46, -2, -59, -29, -127, -87, 6, -73, -123, 17, -54, 68, 46, -55, -46, 52},
        {77, 13, -119, -54, 3, -8, -9, -15, -113, 41, -117, 4, 30, 4, -109, 5, 76, -74, 73, 70, 21, 56, 14, -116, -45, 23, 74, -111, -17, 79, 113, -8, 102, 28, -63, 41, 39, -47, -52, -103, 19, -25, -127, -23, -11, 72, -68, 61, 34, -75, 96, 29, 10, 62, -94, -55, -30, -100, -62, -19, -73, -28, -19, 20},
        {-11, 73, -53, 93, -56, -48, 34, -82, -17, 46, -47, 16, 65, 71, 43, -97, -93, -8, -27, -46, -41, -60, 5, 88, 27, 42, -96, 58, -71, -56, 64, 62, 19, -60, 53, -48, -31, -53, 62, -28, -53, -56, 75, -19, 43, -107, 14, -2, -67, 57, -94, 55, -26, 47, -59, -39, -98, 48, -3, -82, -55, -66, -127, 20},
        {22, -73, -70, -28, 31, -28, 18, 19, -26, -35, -22, -36, 53, -59, -126, 30, 29, -13, 46, 16, -3, -41, -48, 56, 3, 50, 26, 56, -54, -18, -68, 79, -63, 41, 48, 24, 10, 60, 11, 75, -65, 6, -65, -26, -50, 84, 39, 37, -13, 37, 42, 21, 79, 66, -77, -53, 32, -127, 42, -99, -68, 28, -6, -127},
        {13, -47, 79, 61, 74, 38, -13, -98, -58, -18, 9, -37, 30, -22, -5, -41, -55, 29, -38, -3, 56, -55, -38, 15, -12, 14, -10, 24, -33, -71, -127, 29, 27, -53, 6, -22, -41, 63, 36, 48, -42, -3, -46, 40, 11, -68, -36, -32, 13, -108, 63, 56, 24, 43, 11, 56, 33, 14, 17, 40, -27, 21, -61, -24},
        {42, 43, -109, -102, -20, -21, -15, 12, 45, 11, -55, 47, 2, 43, -28, -40, 51, 41, -88, 43, -27, 21, -6, 69, -52, -29, -56, 59, -127, 56, -29, -82, 27, 61, -28, 24, 34, -78, 36, 40, -56, 42, -41, 52, 2, 15, 15, 57, -41, 44, -29, -100, -32, -83, -4, -52, 64, -57, 34, 45, -30, -5, 10, 9},
        {88, -98, -59, -96, 59, -22, 77, -5, 29, 70, -107, -33, -124, 69, 126, -127, 1, -21, 68, -6, -38, -54, -120, -97, -30, 41, 66, 40, 12, 36, -126, -45, -81, -11, 92, -65, 71, 90, 54, 28, 94, -94, 18, 34, 24, 70, -96, 71, 0, -88, -16, 67, 36, -40, 22, -91, -24, -5, 2, -108, 16, -46, -79, 65},
        {15, -9, 24, 19, -100, 34, -84, -69, 2, -24, -36, 32, -34, -8, 76, -58, 4, -61, 82, 56, -6, -4, -40, 29, 66, 44, -50, -89, -127, 6, 5, 46, -54, 51, -17, 33, 51, 59, -17, 60, -61, 25, 87, 61, 59, -31, 48, 62, 27, 40, -39, 11, 11, -23, -121, 56, 21, 61, -52, -20, 2, 23, 35, 70},
    };

    // weight 的 per-channel scale
    const float weight_scales[NUM_CLASSES] = {
        0.00457873f, 0.00372605f, 0.00450073f, 0.00325139f, 0.00422798f,
        0.00384234f, 0.00447673f, 0.00505400f, 0.00299844f, 0.00408859f
    };

    // bias 的 per-channel scale
    const float bias_scales[NUM_CLASSES] = {
        0.00029781f, 0.00024235f, 0.00029273f, 0.00021147f, 0.00027499f,
        0.00024991f, 0.00029117f, 0.00032872f, 0.00019502f, 0.00026593f
    };

    // init function: to initialize memory needed, and opt functions
    // static float compute_weight_scale(const int8_t w[NUM_CLASSES][FEATURE_DIM])
    // {
    //     int max_abs = 0;
    //     for (int j = 0; j < NUM_CLASSES; ++j)
    //         for (int i = 0; i < FEATURE_DIM; ++i) {
    //             int a = w[j][i] < 0 ? -w[j][i] : w[j][i];
    //             if (a > max_abs) max_abs = a;
    //         }
    //     return (float)max_abs / 127.0f;
    // }

    // static float compute_weight_scale_from_float(const float w[NUM_CLASSES][FEATURE_DIM])
    // {
    //     float max_abs = 0.0f;
    //     for (int j = 0; j < NUM_CLASSES; ++j)
    //         for (int i = 0; i < FEATURE_DIM; ++i) {
    //             float a = fabsf(w[j][i]);
    //             if (a > max_abs) max_abs = a;
    //         }
    //     return (max_abs > 0.0f) ? (max_abs / 127.0f) : 1.0f;
    // }

    TfLiteStatus header_init(header_inference *header,
                             TfLiteTensor *input)
    {
        if (!header || !input)
        {
            MicroPrintf("header_init: null pointer");
            return kTfLiteError;
        }

        // 维度校验
        if (input->dims->size != 2 || input->dims->data[1] != FEATURE_DIM)
        {
            MicroPrintf("header_init: input dim mismatch");
            return kTfLiteError;
        }

        // 把 kernel.h 里的参数复制到结构体（RAM），之后可以更新
        header->input = input;

        // 量化参数
        header->in_scale = input->params.scale;
        header->in_zp = input->params.zero_point;

        for (int j = 0; j < NUM_CLASSES; ++j)
            for (int i = 0; i < FEATURE_DIM; ++i)
                header->weights[j][i] = (float)tensor_2[j][i] * weight_scales[j];

        for (int j = 0; j < NUM_CLASSES; ++j)
            header->bias[j] = (float)tensor_1[j] * bias_scales[j];

        for (int i = 0; i < NUM_CLASSES; ++i)
        {
            header->logits[i] = 0.0f;
            header->accum[i] = 0;
        }

        return kTfLiteOk;
    }

    // 纯整数前向：input(int8) * weights(int8) -> accum(int32) + bias
    // 量化参数从 input tensor 的 params 里取
    TfLiteStatus header_forward(header_inference *header)
    {
        if (!header || !header->input)
            return kTfLiteError;

        const int8_t *in = header->input->data.int8;

        // 反量化输入
        float h[FEATURE_DIM];
        for (int i = 0; i < FEATURE_DIM; ++i)
            h[i] = ((float)in[i] - header->in_zp) * header->in_scale;

        // 浮点矩阵乘
        for (int j = 0; j < NUM_CLASSES; ++j)
        {
            float s = header->bias[j];
            for (int i = 0; i < FEATURE_DIM; ++i)
                s += header->weights[j][i] * h[i];
            header->logits[j] = s;
            header->accum[j] = (int32_t)(s * 1000.0f); // 放大转 int32 供 argmax
        }

        return kTfLiteOk;
    }

    int header_predict(const header_inference *header)
    {
        int best = 0;
        for (int j = 1; j < NUM_CLASSES; ++j)
            if (header->accum[j] > header->accum[best])
                best = j;
        return best;
    }

    // 从 int32 logits 计算 softmax 概率（浮点输出，NUM_CLASSES 个）
    static void softmax_from_logits_f(const float *logits, float *probs)
    {
        float max_l = logits[0];
        for (int j = 1; j < NUM_CLASSES; ++j)
            if (logits[j] > max_l)
                max_l = logits[j];
        float sum = 0.0f;
        for (int j = 0; j < NUM_CLASSES; ++j)
        {
            probs[j] = expf(logits[j] - max_l);
            sum += probs[j];
        }
        for (int j = 0; j < NUM_CLASSES; ++j)
            probs[j] /= sum;
    }

    // 交叉熵：label 是 one-hot 的类别下标（0~9），probs 是 softmax 输出
    // 返回 -log(probs[label])，越小越好
    static float cross_entropy(const float *probs, int label)
    {
        // 防止 log(0)，加一个极小值
        const float eps = 1e-7f;
        float p = probs[label];
        if (p < eps)
            p = eps;
        return -logf(p);
    }

    TfLiteStatus header_eval_loss(header_inference *header, int label, float *loss)
    {
        if (!header || !loss || label < 0 || label >= NUM_CLASSES)
            return kTfLiteError;

        // 先做一次前向，确保 logits 是最新的
        TF_LITE_ENSURE_STATUS(header_forward(header));

        float probs[NUM_CLASSES];
        softmax_from_logits_f(header->logits, probs);
        *loss = cross_entropy(probs, label);
        return kTfLiteOk;
    }

    TfLiteStatus header_sgd_update(header_inference *header,
                                   const int8_t *h_int8,
                                   int label,
                                   float lr)
    {
        if (!header || !h_int8 || label < 0 || label >= NUM_CLASSES)
            return kTfLiteError;

        // 反量化输入
        float h[FEATURE_DIM];
        for (int i = 0; i < FEATURE_DIM; ++i)
            h[i] = ((float)h_int8[i] - header->in_zp) * header->in_scale;

        // 浮点前向
        float logits[NUM_CLASSES];
        for (int j = 0; j < NUM_CLASSES; ++j)
        {
            float s = header->bias[j];
            for (int i = 0; i < FEATURE_DIM; ++i)
                s += header->weights[j][i] * h[i];
            logits[j] = s;
        }

        // softmax
        float max_l = logits[0];
        for (int j = 1; j < NUM_CLASSES; ++j)
            if (logits[j] > max_l)
                max_l = logits[j];
        float sum = 0.0f;
        for (int j = 0; j < NUM_CLASSES; ++j)
        {
            logits[j] = expf(logits[j] - max_l);
            sum += logits[j];
        }
        for (int j = 0; j < NUM_CLASSES; ++j)
            logits[j] /= sum;

        // 梯度
        float delta[NUM_CLASSES];
        for (int j = 0; j < NUM_CLASSES; ++j)
            delta[j] = logits[j] - ((j == label) ? 1.0f : 0.0f);

        // 更新 float 权重和偏置
        for (int j = 0; j < NUM_CLASSES; ++j) {
            float max_abs = 0.0f;
            for (int i = 0; i < FEATURE_DIM; ++i) {
                header->weights[j][i] -= lr * delta[j] * h[i];
                if (fabsf(header->weights[j][i]) > max_abs)
                    max_abs = fabsf(header->weights[j][i]);
            }
            header->bias[j] -= lr * delta[j];
            header->weight_scale[j] = (max_abs > 0.0f) ? (max_abs / 127.0f) : 1.0f;
        }

        return kTfLiteOk;
    }

#ifdef __cplusplus
}
#endif