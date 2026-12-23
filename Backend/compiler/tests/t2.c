int main() {
    char c = 'A';
    int x = 2 + 3 * 4;
    int y = (2 + 3) * 4;
    int z = 20 - 5 - 3;
    int w = 100 / 5 / 2;
    print(c);
    print(c + 1);
    print(x);
    print(y);
    print(z);
    print(w);
    /* nested loops: 3x3 */
    int i = 0;
    int count = 0;
    while (i < 3) {
        int j = 0;
        while (j < 3) {
            count = count + 1;
            j = j + 1;
        }
        i = i + 1;
    }
    print(count);
    while (count != 0) { count = count - 1; }
    print(count);
    return x;
}
