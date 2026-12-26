#include "pico/stdlib.h"
#include <stdio.h>
#include "hardware/pwm.h"
#include "hardware/gpio.h"
#include "hardware/uart.h"
#include "pico/multicore.h"
#include "pico/util/queue.h"
#include "pico/critical_section.h"
#include "sid.h"
#include <time.h>
#include "sid_pico.h"
#include "sid_server.h"
#include <string.h>
#include <stdlib.h>

#include "pico/stdlib.h"
#include "pico/cyw43_arch.h"

#include "lwip/pbuf.h"
#include "lwip/tcp.h"

#include "hardware/pio.h"
#include "sidpio.pio.h"

#include "hardware/clocks.h"

#define TCP_PORT 6581
#define DEBUG_printf printf
//#define BUF_SIZE 16384
#define TEST_ITERATIONS 10
// Drop clients that vanish without closing the connection
#define KEEPALIVE_IDLE_MS 10000
#define KEEPALIVE_INTERVAL_MS 5000
#define KEEPALIVE_COUNT 3

#define PAL_CLOCK_HZ 985248
#define NTSC_CLOCK_HZ 1022727

#define CS_DELAY 1
//#define ORIG
#define NET_ENABLED

PIO pio;
uint sm; 
uint offset;

static queue_t command_queue;
// Held while a command moves from the queue to the PIO, so a flush can't miss one
static critical_section_t pio_lock;
static int client_count = 0;

void (*write_sid)(uint8_t,uint8_t,uint16_t);

void write_sid_pio(uint8_t addr,uint8_t data, uint16_t delay) {
    static uint32_t behind = 0;
    uint32_t command = ((uint32_t)delay << 16) | (addr << 8) | data;
    pio_sm_put_blocking(pio, sm, sid_pio_word(command, &behind));

}

void write_sid_orig(uint8_t addr,uint8_t data, uint16_t delay) {

	data &= 0xff;
	addr &= 0x1f;
	
    for(int i  = 0;i < 5; i++) {
		gpio_put(ADDR_OFFSET - i, (addr >> (5 - i)) & 1);
	}
    for(int i = 0;i < 8; i++) {     
        gpio_put(DATA_OFFSET - i, (data >> (8 - i)) & 1);
	}
    gpio_put(CS,0);
    sleep_us(CS_DELAY);	
    gpio_put(CS,1);
    sleep_us(delay);	
	
}

void init_pins() {



    gpio_init(RES);
    gpio_set_dir(RES, GPIO_OUT);
    gpio_put(RES,0);

#ifdef ORIG
    gpio_init(CS);
    gpio_set_dir(CS, GPIO_OUT);
    gpio_init(A0);
    gpio_set_dir(A0, GPIO_OUT);
    gpio_init(A1);
    gpio_set_dir(A1, GPIO_OUT);
    gpio_init(A2);
    gpio_set_dir(A2, GPIO_OUT);
    gpio_init(A3);
    gpio_set_dir(A3, GPIO_OUT);
    gpio_init(A4);
    gpio_set_dir(A4, GPIO_OUT);
    gpio_init(D0);
    gpio_set_dir(D0, GPIO_OUT);
    gpio_init(D1);
    gpio_set_dir(D1, GPIO_OUT);
    gpio_init(D2);
    gpio_set_dir(D2, GPIO_OUT);
    gpio_init(D3);
    gpio_set_dir(D3, GPIO_OUT);
    gpio_init(D4);
    gpio_set_dir(D4, GPIO_OUT);
    gpio_init(D5);
    gpio_set_dir(D5, GPIO_OUT);
    gpio_init(D6);
    gpio_set_dir(D6, GPIO_OUT);
    gpio_init(D7);
    gpio_set_dir(D7, GPIO_OUT);
#endif

    
}
void clock_count(int count) {

    for(int i = 0; i < count; i++) {
        while(gpio_get(CLK) > 0);
        while(gpio_get(CLK) == 0);
    }

}
void sid_reset() {
    gpio_put(RES,0);
    sleep_ms(20);
    gpio_put(RES,1);
    for(int i=0; i < 32; i++) {
        write_sid(i,0,0);    
    }  


}
void sid_start_clock() {
    
    gpio_set_function(18, GPIO_FUNC_PWM);
    
    uint slice_num = pwm_gpio_to_slice_num(18);

    pwm_set_clkdiv(slice_num, 64); // pwm clock should now be running at 1MHz
    pwm_set_wrap(slice_num, 1);
    pwm_set_chan_level(slice_num, PWM_CHAN_A, 1);
    pwm_set_enabled(slice_num, true);

}

void test_beep() {

#ifdef ORIG
    printf("Test Beep\n");
#else 
    printf("Test Beep PIO\n");
#endif
    write_sid(24,15,20);
  
    while(true) {

        printf("Beep\n");
        write_sid(24,21,20);
        write_sid(5,9,20);
        write_sid(6,0,20);
        write_sid(1,48,20);
        write_sid(4,32,20);
        write_sid(4,33,20);
        sleep_ms(2000); 
    }
}
void sid_command() {

#ifdef ORIG
    while(true) {
        uint32_t command = multicore_fifo_pop_blocking();
        uint8_t delayHigh = command >> 24;
        uint8_t delayLow = command >> 16;
        uint8_t reg = command >> 8;
        uint8_t value = command & 0xff;
        write_sid(reg,value, (delayHigh << 8) | delayLow);
    }
#else 
    uint32_t behind = 0;
    while(true) {
        uint32_t command;
        // sleeps until core 0 queues something
        queue_peek_blocking(&command_queue, &command);
        while(pio_sm_is_tx_fifo_full(pio, sm)) {
            tight_loop_contents();
        }
        critical_section_enter_blocking(&pio_lock);
        // may have been flushed since the peek
        if(queue_try_remove(&command_queue, &command)) {
            pio_sm_put(pio, sm, sid_pio_word(command, &behind));
        }
        critical_section_exit(&pio_lock);
    }
#endif
}

size_t sid_queue_free(void) {
    return QUEUE_SIZE - queue_get_level(&command_queue);
}

void sid_queue_push(uint32_t command) {
    queue_add_blocking(&command_queue, &command);
}

void sid_queue_flush(void) {
    uint32_t command;
    // core 1 is also removing entries, so this must never block
    while (queue_try_remove(&command_queue, &command)) {
    }
    // Drop what the PIO hasn't started on. It keeps running as it drives the SID clock.
    critical_section_enter_blocking(&pio_lock);
    pio_sm_clear_fifos(pio, sm);
    critical_section_exit(&pio_lock);
}

// Two PIO instructions per SID clock
static float sid_clkdiv(uint32_t sid_hz) {
    return (float)clock_get_hz(clk_sys) / (2.0f * sid_hz);
}

void sid_set_clock(bool ntsc) {
    pio_sm_set_clkdiv(pio, sm, sid_clkdiv(ntsc ? NTSC_CLOCK_HZ : PAL_CLOCK_HZ));
}

static void client_gone(void) {
    // Don't leave notes hanging when the last client goes
    if (--client_count == 0) {
        sid_server_stop();
    }
}

// Detach the client from its pcb and free it
static void tcp_client_free(sid_client_t *client) {
    tcp_arg(client->pcb, NULL);
    tcp_recv(client->pcb, NULL);
    tcp_err(client->pcb, NULL);
    free(client);
    client_gone();
}

// Returns ERR_ABRT if the pcb was aborted, which must be passed back to lwIP
static err_t tcp_client_close(sid_client_t *client) {
    struct tcp_pcb *pcb = client->pcb;
    tcp_client_free(client);
    err_t err = tcp_close(pcb);
    if (err != ERR_OK) {
        DEBUG_printf("close failed %d, calling abort\n", err);
        tcp_abort(pcb);
        return ERR_ABRT;
    }
    return ERR_OK;
}

bool sid_server_reply(sid_client_t *client, const uint8_t *data, size_t len) {
    // Only called from the lwIP receive callback, so cyw43_arch_lwip_begin is not
    // required. This asserts in debug mode if that stops being true.
    cyw43_arch_lwip_check();
    err_t err = tcp_write(client->pcb, data, len, TCP_WRITE_FLAG_COPY);
    if (err != ERR_OK) {
        DEBUG_printf("Failed to write data %d\n", err);
        return false;
    }
    return true;
}

static err_t tcp_server_recv(void *arg, struct tcp_pcb *tpcb, struct pbuf *p, err_t err) {
    sid_client_t *client = (sid_client_t*)arg;
    if (!p) {
        DEBUG_printf("Client disconnected\n");
        return tcp_client_close(client);
    }

    bool ok = true;
    for (struct pbuf *q = p; q != NULL && ok; q = q->next) {
        ok = sid_server_receive(client, q->payload, q->len);
    }
    tcp_recved(tpcb, p->tot_len);
    pbuf_free(p);

    if (!ok) {
        // The client would wait forever for the lost reply, so drop the connection
        tcp_client_free(client);
        tcp_abort(tpcb);
        return ERR_ABRT;
    }
    return ERR_OK;
}

static void tcp_server_err(void *arg, err_t err) {
    DEBUG_printf("Client connection lost %d\n", err);
    // lwIP has already freed the pcb
    free(arg);
    client_gone();
}

static err_t tcp_server_accept(void *arg, struct tcp_pcb *client_pcb, err_t err) {
    if (err != ERR_OK || client_pcb == NULL) {
        DEBUG_printf("Failure in accept\n");
        return ERR_VAL;
    }

    sid_client_t *client = calloc(1, sizeof(sid_client_t));
    if (!client) {
        DEBUG_printf("failed to allocate client\n");
        return ERR_MEM;
    }
    DEBUG_printf("Client connected\n");

    client_count++;
    client->pcb = client_pcb;
    tcp_arg(client_pcb, client);
    tcp_recv(client_pcb, tcp_server_recv);
    tcp_err(client_pcb, tcp_server_err);

    // Replies are tiny, send them without waiting for earlier ones to be acknowledged
    tcp_nagle_disable(client_pcb);

    ip_set_option(client_pcb, SOF_KEEPALIVE);
    client_pcb->keep_idle = KEEPALIVE_IDLE_MS;
    client_pcb->keep_intvl = KEEPALIVE_INTERVAL_MS;
    client_pcb->keep_cnt = KEEPALIVE_COUNT;

    return ERR_OK;
}

static bool tcp_server_open(void) {
    DEBUG_printf("Starting Sid Pico server at %s on port %u\n", ip4addr_ntoa(netif_ip4_addr(netif_list)), TCP_PORT);

    struct tcp_pcb *pcb = tcp_new_ip_type(IPADDR_TYPE_ANY);
    if (!pcb) {
        DEBUG_printf("failed to create pcb\n");
        return false;
    }

    err_t err = tcp_bind(pcb, NULL, TCP_PORT);
    if (err) {
        DEBUG_printf("failed to bind to port %u\n", TCP_PORT);
        return false;
    }

    struct tcp_pcb *server_pcb = tcp_listen_with_backlog(pcb, 1);
    if (!server_pcb) {
        DEBUG_printf("failed to listen\n");
        tcp_close(pcb);
        return false;
    }

    tcp_accept(server_pcb, tcp_server_accept);

    return true;
}

void run_sid_server_test(void) {
    if (!tcp_server_open()) {
        return;
    }
    while(true) {
        cyw43_arch_poll();
        cyw43_arch_wait_for_work_until(make_timeout_time_ms(100));
    }
}

void test_addr() {
    
     printf("Test\n");
    while(true) {

        for(int i=0;i<8;i++) {
            printf("Addr %02x Data %02x\n",i % 5,i);
            write_sid(1 << i,1 << i,0xffff);
            sleep_ms(500);        
        }
    }
}

int main() {

    static const float pio_freq = 125;
    
    pio = pio0;

    offset = pio_add_program(pio, &sidpio_program);

    sm = pio_claim_unused_sm(pio, true);
    
    stdio_init_all();

#ifdef NET_ENABLED
    printf("Connecting to network\n");
    if (cyw43_arch_init()) {
            printf("failed to initialise\n");
        return 1;
    }

    cyw43_arch_enable_sta_mode();

    printf("Connecting to Wi-Fi... %s\n",WIFI_SSID);
    if (cyw43_arch_wifi_connect_timeout_ms(WIFI_SSID, WIFI_PASSWORD, CYW43_AUTH_WPA2_AES_PSK, 30000)) {
        printf("failed to connect.\n");
        return 1;
    } else {
        printf("Connected.\n");
    }

    // Power saving delays incoming packets, so turn it off completely.
    // CYW43_PERFORMANCE_PM is not enough, it still sleeps after 20ms idle.
    if (cyw43_wifi_pm(&cyw43_state, cyw43_pm_value(CYW43_NO_POWERSAVE_MODE, 20, 1, 1, 1))) {
        printf("failed to set Wi-Fi power mode\n");
    }

#endif

    queue_init(&command_queue, sizeof(uint32_t), QUEUE_SIZE);
    critical_section_init(&pio_lock);
    multicore_launch_core1(sid_command);

    init_pins();

    //sid_start_clock();

#ifndef ORIG
    sidpio_program_init(pio, sm, offset, BASE_PIN, CS, CLK, sid_clkdiv(PAL_CLOCK_HZ));
    write_sid = &write_sid_pio;
#else 
    write_sid = &write_sid_orig;
#endif
    printf("Resetting SID\n");

    
    
    sid_reset();

    //test_beep();

    //test_addr();

    while(1) {
        run_sid_server_test();
    }
    
}

