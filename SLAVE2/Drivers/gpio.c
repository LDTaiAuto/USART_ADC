#include "gpio.h" 

// ================== KHOI TAO 1 CHAN GPIO ==================
void GPIO_PIN_Init(GPIO_InitTypeDef *gpio)
{
    // Bat clock cho port A, B, C
    if (gpio->PORT == GPIOA) RCC->APB2ENR |= (1 << 2);
    else if (gpio->PORT == GPIOB) RCC->APB2ENR |= (1 << 3);
    else if (gpio->PORT == GPIOC) RCC->APB2ENR |= (1 << 4);

    // Xac dinh thanh ghi cau hinh CRL hoac CRH
    volatile uint32_t *config_reg;
    uint8_t pos = (gpio->PIN % 8) * 4; // Vi tri bit cau hinh

    if (gpio->PIN < 8) // Neu la chan 0-7 thi dung CRL
        config_reg = &gpio->PORT->CRL;
    else                // Neu la chan 8-15 thi dung CRH
        config_reg = &gpio->PORT->CRH;

    // Xoa cau hinh cu
    *config_reg &= ~(0xFu << pos);

    // Ghi gia tri MODE va CNF moi vao thanh ghi
    *config_reg |= ((gpio->MODE & 0x3) | ((gpio->CNF & 0x3) << 2)) << pos;

    // Neu la che do input pull-up hoac pull-down thi cau hinh ODR
    if ((gpio->MODE == GPIO_MODE_INPUT) && (gpio->CNF == GPIO_CNF_INPUT_PU_PD))
    {
        if (gpio->PORT->ODR & (1 << gpio->PIN))
            gpio->PORT->ODR |= (1 << gpio->PIN);   // Pull-up
        else
            gpio->PORT->ODR &= ~(1 << gpio->PIN);  // Pull-down
    }
}

// ================== KHOI TAO NHIU CHAN LIEN TIEP ==================
void GPIO_PORT_Init(GPIO_TypeDef *PORT, uint8_t start_pin, uint8_t end_pin,
                    GPIO_Mode_t MODE, GPIO_CNF_t CNF)
{
    GPIO_InitTypeDef pin_cfg;
    pin_cfg.PORT = PORT;
    pin_cfg.MODE = MODE;
    pin_cfg.CNF  = CNF;

    // Lap tu start_pin den end_pin de khoi tao tung chan
    for (uint8_t i = start_pin; i <= end_pin; i++) {
        pin_cfg.PIN = i;
        GPIO_PIN_Init(&pin_cfg);
    }
}

// ================== GHI GIA TRI CHO CHAN ==================
void GPIO_WritePin(GPIO_TypeDef *PORT, uint8_t PIN, uint8_t state)
{
    if (state)
        PORT->BSRR = (1 << PIN);   // Ghi 1 vao BSRR de set bit (output = 1)
    else
        PORT->BRR = (1 << PIN);    // Ghi 1 vao BRR de reset bit (output = 0)
}

// ================== DOC GIA TRI CHAN ==================
uint8_t GPIO_ReadPin(GPIO_TypeDef *PORT, uint8_t PIN)
{
    return (PORT->IDR & (1 << PIN)) ? 1 : 0;  // Tra ve 1 neu muc cao, 0 neu muc thap
}

// ================== DAO TRANG THAI CHAN ==================
void GPIO_TogglePin(GPIO_TypeDef *PORT, uint8_t PIN)
{
    PORT->ODR ^= (1 << PIN);  // XOR de dao trang thai chan
}

// ================== HAM GOI NGAN GON (CACH 2) ==================
void GPIO_Init(GPIO_TypeDef *PORT, uint8_t PIN, GPIO_Mode_t MODE, GPIO_CNF_t CNF)
{
    // Ham nay chi tao cau truc tam roi goi lai GPIO_PIN_Init
    GPIO_InitTypeDef cfg;
    cfg.PORT = PORT;
    cfg.PIN  = PIN;
    cfg.MODE = MODE;
    cfg.CNF  = CNF;
    GPIO_PIN_Init(&cfg);
}

