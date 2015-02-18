/**
 * 
 */
package de.mpg.mpimet.yacgui.utils;

import java.util.ArrayList;
import java.util.Collection;
import java.util.Collections;
import java.util.HashSet;
import java.util.List;
import java.util.Map;
import java.util.Set;

import javax.swing.ImageIcon;

import de.mpg.mpimet.yacgui.ui.MenuPanel;
import de.mpg.mpimet.yacgui.xml.Component;
import de.mpg.mpimet.yacgui.xml.Couple;
import de.mpg.mpimet.yacgui.xml.Grid;
import de.mpg.mpimet.yacgui.xml.Transient;
import de.mpg.mpimet.yacgui.xml.TransientGridRef;

/**
 * Helper class for doing some static operations.
 * 
 * @author teresa
 */
public class Helper {

	public static String createCoupleId(int component1Id, int component2Id) {
		return String.valueOf(component1Id) + "-" + String.valueOf(component2Id);
	}

	/**
	 * Gets the key String value that will be the first, alphabetically sorted.
	 * 
	 * @param couples
	 *            unsorted map with String keys
	 * @return first key String, alphabetically sorted
	 */
	public static String getAlphabeticallyFirst(Map<String, Couple> couples) {
		List<String> keys = new ArrayList<String>(couples.keySet());
		Collections.sort(keys);
		return keys.get(0);
	}

	/**
	 * Gets the key int value at given position, numerically sorted.
	 * 
	 * @param components
	 *            unsorted map with Integer keys
	 * @param position
	 *            index of the element that should be returned
	 * @return key int at position, numerically sorted
	 */
	public static int getKeyAtSortedPosition(Map<Integer, Component> components, int position) {
		List<Integer> keys = new ArrayList<Integer>(components.keySet());
		Collections.sort(keys);
		return keys.get(position);
	}

	/**
	 * Sorts a given List of TransientGridRef by their transientRef values. 
	 * Creates a new List that copies the given List's values, sorts them, and 
	 * returns this new list. The given input list will not be manipulated.
	 * 
	 * @param transientGridRefs
	 * @return new list of given TransientGridRef, sorted by their transientRef
	 */
	public static List<TransientGridRef> sortByTransientRef(List<TransientGridRef> transientGridRefs) {
		List<TransientGridRef> sorted = new ArrayList<TransientGridRef>(transientGridRefs);
		Collections.sort(sorted, TransientGridRef.transientRefComparator);
		return sorted;
	}
	
	public static List<Component> sortByComponentId(List<Component> components) {
		List<Component> sorted = new ArrayList<Component>(components);
		Collections.sort(sorted, Component.idComparator);
		return sorted;
	}
	
	public static List<String> getTransientStandardNames(Map<Integer, Transient> transients) {
		List<String> transientStandardNames = new ArrayList<String>();
		for (Transient t : transients.values()) {
			transientStandardNames.add(t.getTransientStandardName());
		}
		return transientStandardNames;
	}
	
	public static List<String> getAliasNames(Map<Integer, Grid> grids) {
		List<String> aliasNames = new ArrayList<String>();
		for (Grid g : grids.values()) {
			aliasNames.add(g.getAliasName());
		}
		return aliasNames;
	}
	
	public static boolean transientsContain(Map<Integer, Transient> transients,
			String transientStandardName) {
		for (Transient t : transients.values()) {
			if (t.getTransientStandardName().equals(transientStandardName))
				return true;
		}
		return false;
	}
	
	public static boolean gridsContain(Map<Integer, Grid> grids, String aliasName) {
		for (Grid g : grids.values()) {
			if (g.getAliasName().equals(aliasName))
				return true;
		}
		return false;
	}
	
	public static boolean transientsContainAll(Map<Integer, Transient> transients, 
			Collection<String> transientStandardNames) {
		Set<String> names = new HashSet<String>(transientStandardNames);
		for (Transient t : transients.values()) {
			names.remove(t.getTransientStandardName());
		}
		return names.isEmpty();
	}
	
	public static boolean gridsContainAll(Map<Integer, Grid> grids, Collection<String> aliasNames) {
		Set<String> names = new HashSet<String>(aliasNames);
		for (Grid g : grids.values()) {
			names.remove(g.getAliasName());
		}
		return names.isEmpty();
	}
	
    /**
     * @param path
     * @return ImageIcon, or null if the path was invalid.
     */
    public static ImageIcon createImageIcon(String path) {
        java.net.URL imgURL = MenuPanel.class.getResource(path);
        if (imgURL != null) {
            return new ImageIcon(imgURL);
        }
		System.err.println("Couldn't find file: " + path);
		return null;
    }
}