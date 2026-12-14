import java.io.BufferedReader;
import java.io.FileReader;
import java.io.IOException;
import java.math.BigInteger;
import java.util.ArrayList;
import java.util.HashSet;
import java.util.List;
import java.util.Set;

/**
 * Java の BigInteger.isProbablePrime を検査する(出力の形式は check_c と同じ)。
 *
 * <pre>
 *   java_c100  isProbablePrime(100)
 *   java_c1    isProbablePrime(1)  無作為な底の MR を最小の回数にしたもの。100ビット以上は Lucas も行う
 * </pre>
 *
 * 底は無作為なので、java_c1 の結果は実行ごとに変わりうる。
 *
 * 使い方: java Check.java corpus corpus.tsv | java Check.java windows windows.txt
 */
public class Check {
    static String r(boolean b) {
        return b ? "1" : "0";
    }

    public static void main(String[] args) throws IOException {
        if (args[0].equals("corpus")) {
            System.out.println("cat\ttruth\tbits\tn\tjava_c100\tjava_c1");
            try (BufferedReader br = new BufferedReader(new FileReader(args[1]))) {
                String line;
                while ((line = br.readLine()) != null) {
                    String[] f = line.split("\t");
                    BigInteger n = new BigInteger(f[2]);
                    String ns = f[2].length() > 40 ? f[2].substring(0, 40) : f[2];
                    System.out.println(f[0] + "\t" + f[1] + "\t" + n.bitLength() + "\t" + ns + "\t"
                            + r(n.isProbablePrime(100)) + "\t" + r(n.isProbablePrime(1)));
                }
            }
        } else {
            List<BigInteger[]> wins = new ArrayList<>();
            List<Set<BigInteger>> primes = new ArrayList<>();
            try (BufferedReader br = new BufferedReader(new FileReader(args[1]))) {
                String line;
                while ((line = br.readLine()) != null) {
                    if (line.startsWith("W ")) {
                        String[] f = line.split(" ");
                        wins.add(new BigInteger[] {new BigInteger(f[1]), new BigInteger(f[2])});
                        primes.add(new HashSet<>());
                    } else {
                        primes.get(primes.size() - 1).add(new BigInteger(line));
                    }
                }
            }
            for (int w = 0; w < wins.size(); w++) {
                BigInteger lo = wins.get(w)[0], hi = wins.get(w)[1];
                long bad100 = 0, bad1 = 0;
                List<BigInteger> ex1 = new ArrayList<>();
                for (BigInteger n = lo; n.compareTo(hi) < 0; n = n.add(BigInteger.ONE)) {
                    boolean truth = primes.get(w).contains(n);
                    if (n.isProbablePrime(100) != truth) bad100++;
                    if (n.isProbablePrime(1) != truth) {
                        bad1++;
                        if (ex1.size() < 5) ex1.add(n);
                    }
                }
                System.out.println("窓 [" + lo + ", " + hi + "): 素数 " + primes.get(w).size() + " 個");
                System.out.println("  java_c100    食い違い " + bad100 + " 件");
                System.out.println("  java_c1      食い違い " + bad1 + " 件 " + ex1);
            }
        }
    }
}
