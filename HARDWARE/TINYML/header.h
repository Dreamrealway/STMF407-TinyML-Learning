#ifndef HEADER_H
#define HEADER_H

#include <stdint.h>
#include "tensorflow/lite/micro/c/common.h"

#ifdef __cplusplus
extern "C"
{
#endif

    // const float in_scale = 0.06504122f;
    // const int32_t in_zp = -128;
    // const float out_scale = 0.21653183f;
    // const int32_t out_zp = 0;

// 和 kernel.h 里的维度对应
#define FEATURE_DIM 64
#define NUM_CLASSES 10

    typedef struct
    {
        // 可变参数（来自 kernel.h，int8 权重 + int32 偏置）（float，SGD 直接更新）
        float weights[NUM_CLASSES][FEATURE_DIM]; // 10 x 64
        float bias[NUM_CLASSES];                 // 10

        // 可变参数（随权重更新而变）
        float weight_scale[NUM_CLASSES]; // 权重的 scale
        float out_scale;
        int32_t out_zp;

        // 固定参数（backbone 输出的量化，不变）
        float in_scale;
        int32_t in_zp;

        // 运行时张量（由 TFLM 分配或静态分配）
        TfLiteTensor *input;  // [1, 64] int8

        // 临时缓冲
        float logits[NUM_CLASSES];
        int32_t accum[NUM_CLASSES];
    } header_inference;

    // 初始化：把 kernel.h 的参数和 TFLM 的 tensor 接进 ctx
    TfLiteStatus header_init(header_inference *header, TfLiteTensor *input);

    // 前向：优先走 TFLM 的 Mul 算子路径（或你自己写 int8 矩阵乘）
    TfLiteStatus header_forward(header_inference *header);

    // argmax 判断预测
    int header_predict(const header_inference *header);

    TfLiteStatus header_eval_loss(header_inference *header, int label, float *loss);

    TfLiteStatus header_sgd_update(header_inference *header, const int8_t *h_int8, int label, float lr);

#ifdef __cplusplus
}
#endif

#endif // HEADER_H