#include "tensorflow/lite/micro/micro_interpreter.h"
#include "tensorflow/lite/micro/micro_mutable_op_resolver.h"
#include "tensorflow/lite/micro/schema/schema_generated.h"
#include "model_data.h"
#include "header.h"

extern "C" {
#include "lcd.h"
}

constexpr int kTensorArenaSize = 48 * 1024;
static uint8_t tensor_arena[kTensorArenaSize] __attribute__((aligned(16)));

static tflite::MicroMutableOpResolver<10> resolver;  // 10个算子
static tflite::MicroInterpreter *interpreter = nullptr;
static bool tinyml_ready = false;

static header_inference header;

static int tinyml_init(void)
{
    const tflite::Model* model = tflite::GetModel(mnist_model_data);
    LCD_ShowNum(30, 250, model->version(), 1, 16);  // 显示版本号
    if (model->version() != TFLITE_SCHEMA_VERSION){
        LCD_ShowString(30, 210, 240, 16, 16, (u8*)"model version mismatch");
        return -1;
    }

    resolver.AddConv2D();
    resolver.AddMaxPool2D();
    resolver.AddFullyConnected();
    resolver.AddReshape();
    resolver.AddQuantize();
    resolver.AddDequantize();
    resolver.AddMul();      // ← 加这个，Rescaling 可能转成 MUL
    resolver.AddShape();        // ← 加这个
    resolver.AddStridedSlice(); // ← 加这个
    resolver.AddPack();         // ← 加这个

    static tflite::MicroInterpreter interp(
        model, resolver, tensor_arena, kTensorArenaSize);
    interpreter = &interp;

    if (interpreter->AllocateTensors() != kTfLiteOk){
        LCD_ShowString(30, 210, 240, 16, 16, (u8*)"AllocateTensors failed");
        return -1;
    }

    if (header_init(&header, interpreter->output(0)) != kTfLiteOk) {
        LCD_ShowString(30, 210, 240, 16, 16, (u8*)"header init failed");
        return -1;
    }

    LCD_ShowString(30, 210, 240, 16, 16, (u8*)"init ok");
    return 0;
}

extern "C" int tinyml_predict(const int8_t *input, int8_t *output)
{
    if (!tinyml_ready) {
        if (tinyml_init() != 0)
            return -1;
        tinyml_ready = true;
    }

    TfLiteTensor* input_tensor = interpreter->input(0);
    for (int i = 0; i < 28 * 28; i++)
        input_tensor->data.int8[i] = input[i];

    if (interpreter->Invoke() != kTfLiteOk){
        LCD_ShowString(30, 230, 240, 16, 16, (u8*)"Invoke failed");
        return -1;
    }

    // 直接调 header_forward 算 logits
    if (header_forward(&header) != kTfLiteOk) return -1;

    int pred = header_predict(&header);
    for (int i = 0; i < 10; i++)
        output[i] = (i == pred) ? 1 : 0;

    return 0;
}

extern "C" int tinyml_train_step(const int8_t *input, int label, float lr, float *loss_out)
{
    if (!tinyml_ready) {
        if (tinyml_init() != 0) return -1;
        tinyml_ready = true;
    }

    // 1. 28x28 填进模型输入
    TfLiteTensor* input_tensor = interpreter->input(0);
    for (int i = 0; i < 28 * 28; i++)
        input_tensor->data.int8[i] = input[i];

    // 2. backbone 前向，刷新 output(0) 的 64 维特征
    if (interpreter->Invoke() != kTfLiteOk) return -1;

    // 3. 取 64 维特征（就是 output(0)）
    TfLiteTensor* feat = interpreter->output(0);

    // 4. 算 loss（header_eval_loss 内部会再 forward 一次，可接受）
    float loss = 0.0f;
    if (header_eval_loss(&header, label, &loss) != kTfLiteOk) return -1;

    // 5. SGD 更新，传 64 维 int8 特征
    if (header_sgd_update(&header, feat->data.int8, label, lr) != kTfLiteOk) return -1;

    if (loss_out) *loss_out = loss;
    return 0;
}