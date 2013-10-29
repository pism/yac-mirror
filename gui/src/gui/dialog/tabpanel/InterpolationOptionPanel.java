package gui.dialog.tabpanel;

import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.util.ArrayList;
import java.util.List;

import javax.swing.BoxLayout;
import javax.swing.JComboBox;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.border.EmptyBorder;

import util.Default;
import xml.InterpolationMethod;
import xml.Interpolation.AbstractInterpolation;

public class InterpolationOptionPanel extends JPanel {

	private static final long serialVersionUID = 4936278751187365696L;

	private static final String NONE_SELECTED = "none selected";
	private static final String OPTION = "Option ";
	private static final int DEFAULT = 0;

	private int index;

	private AbstractInterpolation[] interpolations;

	private static String[] comboBoxValues;
	
	private JComboBox<String> comboBox;

	/**
	 * @param index
	 *            of this panel, expected to be zero-based
	 */
	public InterpolationOptionPanel(int index) {
		this.index = index;
		loadComboBoxValues();
		loadInterpolations();
		createLayout();
	}

	private static void loadComboBoxValues() {
		List<String> interpolations = new ArrayList<String>();
		interpolations.add(NONE_SELECTED);
		interpolations.addAll(InterpolationMethod.asCollection());
		comboBoxValues = interpolations.toArray(new String[interpolations
				.size()]);
	}
	
	private void loadInterpolations() {
		interpolations = new AbstractInterpolation[comboBoxValues.length];
		for (int i = 0; i < comboBoxValues.length; i++) {
			if (i == 0) {
				interpolations[i] = null;
				continue;
			}
			String method = comboBoxValues[i];
			interpolations[i] = Default.defaultInterpolation(method);
		}
	}

	private void createLayout() {
		// the panel and its layout
		setLayout(new BoxLayout(this, BoxLayout.PAGE_AXIS));

		// panel with JComboBox selector
		JPanel selectionPanel = createSelectionPanel(index);

		// create all views for possible parameters,
		// make those visible that belong to selected interpolation,
		// hide all others

		add(selectionPanel);
		// add parameter panel
	}

	private JPanel createSelectionPanel(final int panelIndex) {
		JPanel selectionPanel = new JPanel();

		// label
		JLabel label = new JLabel(label());
		selectionPanel.add(label);

		// combo box for user selection
		comboBox = new JComboBox<String>(comboBoxValues);
		comboBox.setSelectedIndex(DEFAULT);
		comboBox.setBorder(new EmptyBorder(5, 5, 5, 5));
		selectionPanel.add(comboBox);
		
		// ActionListener for selection event
		comboBox.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent arg0) {
				// TODO
			}
		});
		
		return selectionPanel;
	}
	
	private void select(int index) {
		comboBox.setSelectedIndex(index);
		// TODO
	}

	private String label() {
		return OPTION + String.valueOf(index);
	}
}
