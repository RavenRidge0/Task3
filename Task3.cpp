#include <iostream>
#include <thread> 
#include <latch> 
#include <syncstream> 
#include <string>
#include <vector>
#include <functional> 

const int nt = 3;


void f(const std::string& task_name, int i) {
    std::osyncstream bout(std::cout);
    bout << "З набору " << task_name << " виконано дію " << (i + 1) << ".\n";

}

void do_work(const std::string& task_name, int num_actions) {
    for (int i = 0; i < num_actions; ++i) {
        f(task_name, i);
    }
}

void worker0(
    std::latch& node2, std::latch& node4,
    std::latch& node6, std::latch& node_final)
{
    do_work("A", 7);
    node2.count_down();

    node2.wait();
    do_work("D", 6);
    node4.count_down();

    node4.wait();
    do_work("G", 4);
    node6.count_down();

    node6.wait();
    do_work("J", 9);
    node_final.count_down();
}

void worker1(
    std::latch& node2, std::latch& node3, std::latch& node4,
    std::latch& node5, std::latch& node7, std::latch& node_final)
{
    do_work("B", 7);
    node3.count_down();

    node2.wait();
    do_work("E", 7);
    node5.count_down();

    node4.wait();
    do_work("H", 7);
    node7.count_down();

    node7.wait();
    do_work("K", 5);
    node_final.count_down();
}

void worker2(
    std::latch& node3, std::latch& node5, std::latch& node7)
{
    do_work("C", 6);
    node3.count_down();

    node3.wait();
    do_work("F", 4);
    node5.count_down();

    node5.wait();
    do_work("I", 4);
    node7.count_down();


}


int main() {
    std::osyncstream bout(std::cout);
    bout << "Обчислення розпочато.\n";
    bout.emit();

    std::latch latch_N2_ready(1);
    std::latch latch_N3_ready(2);
    std::latch latch_N4_ready(1);
    std::latch latch_N5_ready(2);
    std::latch latch_N6_ready(1);
    std::latch latch_N7_ready(2);
    std::latch latch_N8_ready(2);

    std::vector<std::jthread> threads;
    threads.reserve(nt);

    // --- Запуск nt потоків з жорстко кодованими завданнями ---
    // (Згідно з обмеженням, ми запускаємо рівно nt=3 потоки)

    // Запуск потоку 1 (worker0)
    threads.emplace_back(worker0,
        std::ref(latch_N2_ready), std::ref(latch_N4_ready),
        std::ref(latch_N6_ready), std::ref(latch_N8_ready)
    );

    // Запуск потоку 2 (worker1)
    threads.emplace_back(worker1,
        std::ref(latch_N2_ready), std::ref(latch_N3_ready), std::ref(latch_N4_ready),
        std::ref(latch_N5_ready), std::ref(latch_N7_ready), std::ref(latch_N8_ready)
    );

    // Запуск потоку 3 (worker2)
    threads.emplace_back(worker2,
        std::ref(latch_N3_ready), std::ref(latch_N5_ready), std::ref(latch_N7_ready)
    );

    // Головний потік (main) не виконує дій, лише чекає на завершення
    // всього обчислення (тобто на готовність фінального вузла N8).
    latch_N8_ready.wait();

    bout << "Обчислення завершено.\n";
    bout.emit();

    return 0;
}