/**
 * 
 */
package util;

import gui.MenuPanel;

import java.util.ArrayList;
import java.util.Collections;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

import javax.swing.ImageIcon;

import xml.Component;
import xml.Couple;
import xml.TransientGridRef;

/**
 * Helper class for doing some static operations.
 * 
 * @author teresa
 */
public class LittleHelper {

	public static String createCoupleId(int component1Id, int component2Id) {
		return String.valueOf(component1Id) + "-"
				+ String.valueOf(component2Id);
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
	public static int getKeyAtSortedPosition(
			Map<Integer, Component> components, int position) {
		List<Integer> keys = new ArrayList<Integer>(components.keySet());
		Collections.sort(keys);
		return keys.get(position);
	}

	public static List<TransientGridRef> sortByTransientRef(
			List<TransientGridRef> transientGridRefs) {
		// transient_ref : transientGridRef
		Map<Integer, TransientGridRef> transientRefs = 
				new HashMap<Integer, TransientGridRef>();
		for (TransientGridRef transientGridRef : transientGridRefs) {
			transientRefs.put(transientGridRef.getGridRef(), transientGridRef);
		}

		// sort keys
		List<Integer> sortedKeys = new ArrayList<Integer>(
				transientRefs.keySet());
		Collections.sort(sortedKeys);

		// sort TransientGridRefs
		List<TransientGridRef> sorted = new ArrayList<TransientGridRef>();
		for (int transientRef : sortedKeys) {
			sorted.add(transientRefs.get(transientRef));
		}		
		return sorted;
	}
	
	/** 
	 * @returns ImageIcon, or null if the path was invalid. 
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
