import java.io.File
import kotlin.system.measureNanoTime
import org.freetunnel.android.SplitRules

/** Measure the full-family bypass check using the rule file written by GeoBench. */
fun main(args: Array<String>) {
    // Default bypass lists plus the two automatic adapter exclusions.
    val entries = File(args.single()).readLines() + listOf("0.0.0.0/8", "224.0.0.0/3")
    fun time() = measureNanoTime { check(!SplitRules.coversAddressFamily(entries)) }
    repeat(5) { time() }
    val median = List(11) { time() }.sorted()[5]
    println("Address family coverage check: ${median / 1e6} ms")
}
