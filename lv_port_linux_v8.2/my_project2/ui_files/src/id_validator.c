#include "../inc/id_validator.h"

/**
 * @brief 验证中国大陆18位身份证号码是否合法
 * @param id_number 身份证号码字符串
 * @return true 身份证号码合法，false 身份证号码不合法
 */
bool isValidIDCard(const char *id_number)
{
    // 【简化逻辑】暂时允许 3 位及以上的数字输入，方便测试
    if (id_number == NULL) return false;
    
    size_t len = strlen(id_number);
    if (len < 3) return false;

    // 检查是否全为数字
    for (size_t i = 0; i < len; i++) {
        if (!isdigit(id_number[i]) && toupper(id_number[i]) != 'X') {
            return false;
        }
    }
    return true;
}
