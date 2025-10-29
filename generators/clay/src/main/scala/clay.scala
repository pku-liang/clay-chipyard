package clay

import chisel3._
import chisel3.util._
import chisel3.experimental.IntParam

import org.chipsalliance.cde.config.{Field, Parameters, Config}
import freechips.rocketchip.tile._
import freechips.rocketchip.diplomacy._

case class ClayConfig(
  backend: String,
  arch: String,
  core_count: Int,
  top_module: String,
  name: String,
  vsrc: List[String]
)

class WithClayAccel(clay_config: ClayConfig) extends Config((site, here, up) => {
  case BuildRoCC => up(BuildRoCC) ++ Seq(
    (p:Parameters) => {
      val rocc = LazyModule(new ClayBlackbox(OpcodeSet.all, clay_config.vsrc, clay_config.top_module, Nil)(p))
      rocc
    }
  )
})

import org.chipsalliance.diplomacy.lazymodule._
import freechips.rocketchip.rocket.HellaCacheIO

class RoCCCoreIOForClay(val nRoCCCSRs: Int = 0)(implicit p: Parameters) extends CoreBundle()(p) {
  val cmd = Flipped(Decoupled(new RoCCCommand))
  val resp = Decoupled(new RoCCResponse)
  val mem = new HellaCacheIO
  val busy = Output(Bool())
  val csrs = Flipped(Vec(nRoCCCSRs, new CustomCSRIO))
}

class ClayBlackbox(opcodes: OpcodeSet, blackBoxFiles: List[String], topModule: String, csrList: Seq[CustomCSR])(implicit p: Parameters)
    extends LazyRoCC(opcodes, 0, false, csrList) {
  override lazy val module = new ClayBlackboxModuleImp(this, blackBoxFiles, topModule)
}

class ClayBlackboxModuleImp(outer: ClayBlackbox, blackBoxFiles: List[String], topModule: String)(implicit p: Parameters)
    extends LazyRoCCModuleImp(outer)
    with RequireSyncReset
    with HasCoreParameters {
  val blackbox = {
    val roccIo = io
    Module(
      new BlackBox() with HasBlackBoxPath {
        val io = IO( new Bundle {
                      val clock = Input(Clock())
                      val reset = Input(Reset())
                      val rocc = new RoCCCoreIOForClay(outer.roccCSRs.size)
                    })
        override def desiredName: String = topModule
        val chipyardDir = System.getProperty("user.dir")
        blackBoxFiles.foreach { file =>
          addPath(file)
        }
      }
    )
  }

  blackbox.io.clock := clock
  blackbox.io.reset := reset

  blackbox.io.rocc.cmd <> io.cmd
  io.resp <> blackbox.io.rocc.resp
  io.mem <> blackbox.io.rocc.mem
  io.busy := blackbox.io.rocc.busy
  io.csrs <> blackbox.io.rocc.csrs
}
