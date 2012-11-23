package junit;

import static org.junit.Assert.*;

import org.junit.BeforeClass;
import org.junit.Test;

import util.Align;

public class AlignTest {
	
	private static Align left;
	private static Align right;
	
	@BeforeClass
	public static void setUpOnce() {
		left = Align.LEFT;
		right = Align.RIGHT;
	}

	@Test
	public void testGetOther() {
		assertTrue(left.getOther() == Align.RIGHT);
		assertTrue(right.getOther() == Align.LEFT);
	}

	@Test
	public void testIsLeft() {
		assertTrue(left.isLeft());
		assertFalse(right.isLeft());
	}

	@Test
	public void testIsRight() {
		assertTrue(right.isRight());
		assertFalse(left.isRight());
	}

}
