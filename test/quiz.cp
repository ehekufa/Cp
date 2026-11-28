fn main() {
    label("СНЕЖНАЯ ЗАДАЧКА · C+ MINI DEMO");
    print("На ёлке горело 12 огней. 5 погасли.");
    let answer = 12 - 5;
    print("Сколько огней осталось гореть?");
    if (button("show-answer", "Показать ответ")) {
        print(answer);
        print("Ответ вычислен программой на C+.");
    }
}
