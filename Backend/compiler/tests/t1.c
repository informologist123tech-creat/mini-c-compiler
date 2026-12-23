// sample from the grammar PDF
int main() {
    int i = 1;
    int sum = 0;
    while (i < 6) {
        sum = sum + i * 2;
        i = i + 1;
    }
    print(sum);
    return 0;
}
