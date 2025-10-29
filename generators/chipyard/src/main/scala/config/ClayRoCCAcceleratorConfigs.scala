// Copyright 2025 Clay
// SPDX-License-Identifier: Apache-2.0

package chipyard

import org.chipsalliance.cde.config.Config
import org.json4s._
import org.json4s.native.JsonMethods._
import org.json4s.{DefaultFormats, Formats}
import scala.io.Source
import clay.ClayConfig

object ClayConfigParser {
  implicit val formats: Formats = DefaultFormats

  def parseConfig(path: String = "clay_config.json"): ClayConfig = {
    val jsonStr = Source.fromFile(path).getLines().mkString
    val json = parse(jsonStr)
    json.extract[ClayConfig]
  }
}

class ClayRocketConfig extends Config(
  {
    val clayConf = ClayConfigParser.parseConfig()
    val base = new clay.WithClayAccel(clayConf)
    val base_with_arch = if (clayConf.arch == "rv32") {
      base ++ new freechips.rocketchip.rocket.WithRV32
    } else if (clayConf.arch == "rv64") {
      base
    } else {
      throw new Exception(s"Unsupported arch: ${clayConf.arch} in clay_config.json")
    }
    base_with_arch ++ new freechips.rocketchip.rocket.WithNSmallCores(clayConf.core_count) ++ new chipyard.config.AbstractConfig
  }
)
