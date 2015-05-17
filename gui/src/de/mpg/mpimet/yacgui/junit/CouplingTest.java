package de.mpg.mpimet.yacgui.junit;

import static org.junit.Assert.assertEquals;
import static org.junit.Assert.assertFalse;
import static org.junit.Assert.fail;

import java.util.HashMap;
import java.util.Map;

import org.junit.Test;

import de.mpg.mpimet.yacgui.xml.Calendar;
import de.mpg.mpimet.yacgui.xml.Component;
import de.mpg.mpimet.yacgui.xml.Couple;
import de.mpg.mpimet.yacgui.xml.Coupling;
import de.mpg.mpimet.yacgui.xml.Dates;
import de.mpg.mpimet.yacgui.xml.Grid;
import de.mpg.mpimet.yacgui.xml.TimestepUnit;
import de.mpg.mpimet.yacgui.xml.Transient;

public class CouplingTest {

	@Test
	public void testHashCode() {
		fail("Not yet implemented");
	}

	@Test
	public void testCoupling() {
		fail("Not yet implemented");
	}

	@Test
	public void testCouplingMapOfIntegerComponentMapOfIntegerTransientMapOfIntegerGridDatesTimestepUnitMapOfStringCouple() {
		fail("Not yet implemented");
	}

	@Test
	public void testAddComponent() {
		fail("Not yet implemented");
	}

	@Test
	public void testAddCouple() {
		fail("Not yet implemented");
	}

	@Test
	public void testGetComponents() {
		fail("Not yet implemented");
	}

	@Test
	public void testGetTransients() {
		fail("Not yet implemented");
	}

	@Test
	public void testGetGrids() {
		fail("Not yet implemented");
	}

	@Test
	public void testGetDates() {
		fail("Not yet implemented");
	}

	@Test
	public void testGetTimestepUnit() {
		fail("Not yet implemented");
	}

	@Test
	public void testGetCouples() {
		fail("Not yet implemented");
	}

	@Test
	public void testSetComponents() {
		fail("Not yet implemented");
	}

	@Test
	public void testSetTransients() {
		fail("Not yet implemented");
	}

	@Test
	public void testSetGrids() {
		fail("Not yet implemented");
	}

	@Test
	public void testSetDates() {
		fail("Not yet implemented");
	}

	@Test
	public void testSetTimestepUnit() {
		fail("Not yet implemented");
	}

	@Test
	public void testSetCouples() {
		fail("Not yet implemented");
	}

	@Test
	public void testEqualsObject() {
		Coupling coupling1 = createDummyCoupling();
		Coupling coupling2 = createDummyCoupling();
		Coupling coupling3 = new Coupling();
		assertEquals(coupling1, coupling2);
		assertFalse(coupling1.equals(coupling3));
	}

	private static Coupling createDummyCoupling() {
		Map<Integer, Component> components = new HashMap<Integer, Component>();
		Map<Integer, Transient> transients = new HashMap<Integer, Transient>();
		Map<Integer, Grid> grids = new HashMap<Integer, Grid>();
		Dates dates = new Dates("start", "end", Calendar.PROLEPTIC_GREGORIAN);
		TimestepUnit timestepUnit = TimestepUnit.DAY;
		Map<String, Couple> couples = new HashMap<String, Couple>();
		boolean stdoutRedirect = false;
		boolean rootRedirect = false;
		Coupling coupling = new Coupling(stdoutRedirect, rootRedirect, components, transients, grids, dates,
				timestepUnit, couples);
		return coupling;
	}
}
