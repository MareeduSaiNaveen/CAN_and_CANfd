using System;
using System.Collections.Generic;
using System.Linq;
using Vector.Tools;
using Vector.CANoe.Runtime;
using Vector.CANoe.Sockets;
using Vector.CANoe.Threading;
using Vector.Diagnostics;
using Vector.Scripting.UI;
using Vector.CANoe.TFS;
using Vector.CANoe.VTS;


public class MyECU_TestModule : TestModule
{

	public override void Main() 
	{
		PowerSupplyMyECUTest();
	}

	[TestCase]
	public void PowerSupplyMyECUTest()
	{
		int powerOff = VTT.MyECU.Controller.PowerSupply.OFF;
		int powerOn = VTT.MyECU.Controller.PowerSupply.ON;

		VTT.MyECU.Controller.PowerSupply.Value = powerOff;
		Execution.Wait(10);
		Assert.IsEqual(powerOff, VTT.MyECU.Controller.PowerSupply.Value,
			"The Power Supply of ECU 'MyECU' should be turned off.");

		VTT.MyECU.Controller.PowerSupply.Value = powerOn;
		Execution.Wait(10);
		Assert.IsEqual(powerOn, VTT.MyECU.Controller.PowerSupply.Value,
			"The Power Supply of ECU 'MyECU' should be turned on.");
	}

}