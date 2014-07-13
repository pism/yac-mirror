package gui.dialog.tabpanel;

import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.util.ArrayList;
import java.util.HashMap;
import java.util.List;
import java.util.Map;

import javax.swing.BoxLayout;
import javax.swing.JCheckBox;
import javax.swing.JComboBox;
import javax.swing.JComponent;
import javax.swing.JFormattedTextField;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.JTextField;
import javax.swing.border.EmptyBorder;

import util.Default;
import xml.interpolation.Interpolation;
import xml.interpolation.InterpolationMethod;
import xml.interpolation.AverageInterpolation;
import xml.interpolation.ConservativeInterpolation;
import xml.interpolation.FixedValueInterpolation;
import xml.interpolation.NNearestNeighborInterpolation;
import xml.interpolation.ConservativeInterpolation.Normalisation;
import xml.interpolation.PatchRecoveryInterpolation;

public class InterpolationPanel extends JPanel {

	private static final long serialVersionUID = 4936278751187365696L;

	private static final String NONE_SELECTED = "none selected";
	private static final String OPTION = "Option ";
	
	//for average
	//TODO: I had to make it this way, cause parameterComponents needs to distinguish it with partial coverage from conservative
	private static final String LABEL_AVERAGE_PARTIAL_COVERAGE = "partial coverage (average): ";
	
	//for n-nearest neighbor
	private static final String LABEL_N = "n: ";
	
	//for conservative
	private static final String LABEL_ENFORCED_CONSERVATION = "enforced_conservation: ";
	private static final String LABEL_PARTIAL_COVERAGE = "partial coverage: ";
	private static final String LABEL_NORMALISATION = "normalisation: ";
	
	//for patch-recovery
	private static final String LABEL_POLYNOMIAL_ORDER = "polynomial order: ";
	private static final String LABEL_GAUSS_ORDER = "gauss order: ";
	
	//for fixed value
	private static final String LABEL_USER_VALUE = "user value: ";
	
	private static final int DEFAULT_SELECTED_INDEX = 0;

	private int index;

	private Interpolation[] interpolations;

	private static String[] comboBoxValues;

	private JPanel[] parameterPanels;
	
	private Map<String, JComponent> parameterComponents = new HashMap<String, JComponent>();

	private JComboBox<String> comboBox;

	public interface InterpolationOptionListener {
		public void update();
	}

	private InterpolationOptionListener listener;

	/**
	 * @param index
	 *            of this panel, expected to be zero-based
	 */
	public InterpolationPanel(InterpolationOptionListener listener, int index) {
		this.index = index;
		this.listener = listener;
		loadComboBoxValues();
		loadInterpolations();
		createLayout();
	}

	public InterpolationPanel(InterpolationOptionListener listener, int index, 
			Interpolation interpolation) {
		this.index = index;
		this.listener = listener;
		loadComboBoxValues();
		loadInterpolations(interpolation);
		createLayout();
		setPreselectedInterpolation(interpolation);
	}

	public Interpolation getActiveInterpolation() {
		int index = comboBox.getSelectedIndex();
		updateInterpolationWithParameters(index);
		return interpolations[index];
	}

	private static void loadComboBoxValues() {
		List<String> interpolations = new ArrayList<String>();
		interpolations.add(NONE_SELECTED);
		interpolations.addAll(InterpolationMethod.asCollection());
		comboBoxValues = interpolations.toArray(new String[interpolations.size()]);
	}

	private void loadInterpolations() {
		interpolations = new Interpolation[comboBoxValues.length];
		for (int i = 0; i < comboBoxValues.length; i++) {
			if (i == 0) {
				interpolations[i] = null;
				continue;
			}
			String method = comboBoxValues[i];
			interpolations[i] = Default.defaultInterpolation(method);
		}
	}
	
	private void loadInterpolations(Interpolation interpolation) {
		loadInterpolations(); //TODO is this call necessary?
		
		interpolations = new Interpolation[comboBoxValues.length];
		for (int i = 0; i < comboBoxValues.length; i++) {
			if (i == 0) {
				interpolations[i] = null;
				continue;
			}
			String method = comboBoxValues[i];
			Interpolation tmp = Default.defaultInterpolation(method);
			if (tmp.getInterpolationMethod().equals(interpolation.getInterpolationMethod())) {
				interpolations[i] = interpolation;
			} else {
				interpolations[i] = tmp;
			}
		}
	}

	private void createLayout() {
		// set up a vertical layout
		setLayout(new BoxLayout(this, BoxLayout.PAGE_AXIS));

		// panel with JComboBox selector
		JPanel selectionPanel = createSelectionPanel();
		add(selectionPanel);

		// Create all views for possible parameters, make those visible that belong to selected interpolation,
		// hide all others.
		parameterPanels = createParameterPanels();
		for (JPanel parameterPanel : parameterPanels) {
			if (parameterPanel != null) {
				add(parameterPanel);
			}
		}
		setVisible(comboBox.getSelectedIndex());
	}

	private JPanel createSelectionPanel() {
		JPanel selectionPanel = new JPanel();

		// label
		JLabel label = new JLabel(label());
		selectionPanel.add(label);

		// combo box for user selection
		comboBox = new JComboBox<String>(comboBoxValues);
		comboBox.setSelectedIndex(DEFAULT_SELECTED_INDEX);
		comboBox.setBorder(new EmptyBorder(5, 5, 5, 5));
		comboBox.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent arg0) {
				int index = comboBox.getSelectedIndex();
				setVisible(index);
			}
		});
		selectionPanel.add(comboBox);

		return selectionPanel;
	}

	private JPanel[] createParameterPanels() {
		JPanel[] parameterPanels = new JPanel[comboBoxValues.length];
		for (int i = 0; i < comboBoxValues.length; i++) {
			String methodValue = comboBoxValues[i];
			parameterPanels[i] = createParameterPanel(methodValue);
		}
		return parameterPanels;
	}

	/**
	 * TODO: big refactoring is needed: why do we create a lot of panes when we don't need to show them all
	 * 
	 * @param methodValue
	 * @return
	 */
	private JPanel createParameterPanel(String methodValue) {
		// convert to enum
		InterpolationMethod method = InterpolationMethod.objectFromString(methodValue);

		// if value not part of enum, return null
		if (method == null)
			return null;

		JPanel parameterPanel;
		switch (method) {
		case AVERAGE:
			parameterPanel = new JPanel();
			
			//average partial coverage
			JPanel averagePartialCoveragePanel = new JPanel();
			averagePartialCoveragePanel.add(new JLabel(LABEL_AVERAGE_PARTIAL_COVERAGE));
			JCheckBox averagePartialCoverageCheckBox = new JCheckBox();
			averagePartialCoveragePanel.add(averagePartialCoverageCheckBox);
			parameterComponents.put(LABEL_AVERAGE_PARTIAL_COVERAGE, averagePartialCoverageCheckBox);
			parameterPanel.add(averagePartialCoveragePanel);
			break;
		case N_NEAREST_NEIGHBOR:
			parameterPanel = new JPanel();
			// n
			JLabel nLabel = new JLabel(LABEL_N);
			JFormattedTextField nInputField = new JFormattedTextField();
			nInputField.setColumns(5);
			nInputField.setValue(new Integer(Default.INTERPOLATION_ATTR_N));
			nInputField.setHorizontalAlignment(JTextField.RIGHT);
			parameterPanel.add(nLabel);
			parameterPanel.add(nInputField);
			parameterComponents.put(LABEL_N, nInputField);
			break;
		case CONSERVATIVE:
			parameterPanel = new JPanel();
			parameterPanel.setLayout(new BoxLayout(parameterPanel, BoxLayout.PAGE_AXIS));
			
			//enforced conservation
			JPanel enforcedConsrvnPanel = new JPanel();
			enforcedConsrvnPanel.add(new JLabel(LABEL_ENFORCED_CONSERVATION));
			JCheckBox enforcedConsrvnCheckBox = new JCheckBox(); 
			enforcedConsrvnPanel.add(enforcedConsrvnCheckBox);
			parameterComponents.put(LABEL_ENFORCED_CONSERVATION, enforcedConsrvnCheckBox);
			parameterPanel.add(enforcedConsrvnPanel);
			
			// partial coverage
			JPanel partialCoveragePanel = new JPanel();
			partialCoveragePanel.add(new JLabel(LABEL_PARTIAL_COVERAGE));
			JCheckBox partialCoverageCheckBox = new JCheckBox();
			partialCoveragePanel.add(partialCoverageCheckBox);
			parameterComponents.put(LABEL_PARTIAL_COVERAGE, partialCoverageCheckBox);
			parameterPanel.add(partialCoveragePanel);
			
			// normalisation
			JPanel normalisationPanel = new JPanel();
			normalisationPanel.add(new JLabel(LABEL_NORMALISATION));
			JComboBox<String> normalisationComboBox = new JComboBox<String>(new String[] {
					Normalisation.FRACAREA.toString(), Normalisation.DESTAREA.toString() });
			normalisationPanel.add(normalisationComboBox);
			parameterComponents.put(LABEL_NORMALISATION, normalisationComboBox);
			parameterPanel.add(normalisationPanel);
			break;
		case PATCH_RECOVERY:
			parameterPanel = new JPanel();
			parameterPanel.setLayout(new BoxLayout(parameterPanel,
					BoxLayout.PAGE_AXIS));
			JPanel first = new JPanel(); // TODO: remove all this sequence variables, go for sensible names
			JPanel second = new JPanel();
			// polynomial order
			JLabel pOLabel = new JLabel(LABEL_POLYNOMIAL_ORDER);
			JFormattedTextField pOInputField = new JFormattedTextField();
			pOInputField.setColumns(5);
			pOInputField.setValue(new Integer(
					Default.INTERPOLATION_ATTR_POLYNOMIAL_ORDER));
			pOInputField.setHorizontalAlignment(JTextField.RIGHT);
			first.add(pOLabel);
			first.add(pOInputField);
			parameterComponents.put(LABEL_POLYNOMIAL_ORDER, pOInputField);
			// gauss order
			JLabel gOLabel = new JLabel(LABEL_GAUSS_ORDER);
			JFormattedTextField gOInputField = new JFormattedTextField();
			gOInputField.setColumns(5);
			gOInputField.setValue(new Integer(Default.INTERPOLATION_ATTR_GAUSS_ORDER));
			gOInputField.setHorizontalAlignment(JTextField.RIGHT);
			second.add(gOLabel);
			second.add(gOInputField);
			parameterComponents.put(LABEL_GAUSS_ORDER, gOInputField);
			parameterPanel.add(first);
			parameterPanel.add(second);
			break;
		case FIXED_VALUE:
			parameterPanel = new JPanel();
			// user value
			JLabel userValueLabel = new JLabel(LABEL_USER_VALUE);
			JFormattedTextField userValueInputField = new JFormattedTextField();
			userValueInputField.setColumns(10);
			userValueInputField.setValue(new Double(Default.INTERPOLATION_ATTR_USER_VALUE));
			userValueInputField.setHorizontalAlignment(JTextField.RIGHT);
			parameterPanel.add(userValueLabel);
			parameterPanel.add(userValueInputField);
			parameterComponents.put(LABEL_USER_VALUE, userValueInputField);
			break;
		default:
			parameterPanel = null;
			break;
		}

		// if none of the above cases, returns null
		return parameterPanel;
	}

	private void updateInterpolationWithParameters(int index) {
		String methodValue = comboBoxValues[index];

		// convert to enum
		InterpolationMethod method = InterpolationMethod.objectFromString(methodValue);
		
		// if value not part of enum, return
		if (method == null)
			return;
		
		// get the JPanel holding the parameter input fields
		JPanel parameterPanel = parameterPanels[index];
		// if it is null, return
		if (parameterPanel == null)
			return;
		
		// according to the method, get the parameter values
		switch (method) {
		case AVERAGE:
			JCheckBox averagePartialCoverageCheckBox = (JCheckBox) parameterComponents.get(LABEL_AVERAGE_PARTIAL_COVERAGE);
			boolean averagePartialCoverage = (averagePartialCoverageCheckBox.isSelected());
			AverageInterpolation average = new AverageInterpolation(averagePartialCoverage);
			interpolations[index] = average;			
			break;
		case N_NEAREST_NEIGHBOR:
			JFormattedTextField nInputField = (JFormattedTextField) parameterComponents.get(LABEL_N);
			String nValue = nInputField.getText();
			NNearestNeighborInterpolation nNearestNeighbor = new NNearestNeighborInterpolation(Integer.valueOf(nValue));
			interpolations[index] = nNearestNeighbor;
			break;
		case CONSERVATIVE:
			JCheckBox enforcedConsrvnCheckBox = (JCheckBox) parameterComponents.get(LABEL_ENFORCED_CONSERVATION);
			boolean enforcedConservation = (enforcedConsrvnCheckBox.isSelected());
			
			JCheckBox partialCoverageCheckBox = (JCheckBox) parameterComponents.get(LABEL_PARTIAL_COVERAGE);
			boolean partialCoverage = (partialCoverageCheckBox.isSelected());
			
			@SuppressWarnings("unchecked")
			JComboBox<String> normalisationComboBox = (JComboBox<String>) parameterComponents.get(LABEL_NORMALISATION);
			String normalisationValue = (String) normalisationComboBox.getSelectedItem();
			
			Normalisation normalisation = Normalisation.objectFromString(normalisationValue);
			ConservativeInterpolation conservative = new ConservativeInterpolation(enforcedConservation, 
					partialCoverage, normalisation);
			
			interpolations[index] = conservative;
			break;
		case PATCH_RECOVERY:
			JFormattedTextField pOInputField = (JFormattedTextField) parameterComponents.get(LABEL_POLYNOMIAL_ORDER);
			String pOValue = pOInputField.getText();
			JFormattedTextField gOInputField = (JFormattedTextField) parameterComponents.get(LABEL_GAUSS_ORDER);
			String gOValue = gOInputField.getText();
			PatchRecoveryInterpolation patchRecovery = 
					new PatchRecoveryInterpolation(Integer.valueOf(pOValue), Integer.valueOf(gOValue));
			interpolations[index] = patchRecovery;
			break;
		case FIXED_VALUE:
			JFormattedTextField userValueInputField = (JFormattedTextField) parameterComponents.get(LABEL_USER_VALUE);
			String userValue = userValueInputField.getText();
			FixedValueInterpolation fixedValue = new FixedValueInterpolation(Double.valueOf(userValue));
			interpolations[index] = fixedValue;
			break;
		default:
			break;
		}
	}
	
	private void updateParametersWithInterpolation(int index, Interpolation interpolation) {
		InterpolationMethod method = interpolation.getInterpolationMethod();
		
		// index 0 means, no interpolation is selected: return
		if (index == 0)
			return;
		
		// get the JPanel holding the parameter input fields
		JPanel parameterPanel = parameterPanels[index];
		// if it is null, return
		if (parameterPanel == null)
			return;
		
		// according to the method, set the parameter values
		switch (method) {
		case AVERAGE:
			AverageInterpolation average = (AverageInterpolation) interpolation;
			JCheckBox averagePartialCoverageCheckBox = (JCheckBox) parameterComponents.get(LABEL_AVERAGE_PARTIAL_COVERAGE);
			averagePartialCoverageCheckBox.setSelected(average.getPartialCoverage());
			break;
		case N_NEAREST_NEIGHBOR:
			NNearestNeighborInterpolation nnearestNeighbor = (NNearestNeighborInterpolation) interpolation;
			JFormattedTextField nInputField = (JFormattedTextField) parameterComponents.get(LABEL_N);
			nInputField.setText(String.valueOf(nnearestNeighbor.getN()));
			break;
		case CONSERVATIVE:
			ConservativeInterpolation conservative = (ConservativeInterpolation) interpolation;
			
			JCheckBox enforcedConsrvnCheckBox = (JCheckBox) parameterComponents.get(LABEL_ENFORCED_CONSERVATION);
			enforcedConsrvnCheckBox.setSelected(conservative.getEnforcedConservation()); 
			
			JCheckBox partialCoverageCheckBox = (JCheckBox) parameterComponents.get(LABEL_PARTIAL_COVERAGE);
			partialCoverageCheckBox.setSelected(conservative.getPartialCoverage());
			
			@SuppressWarnings("unchecked")
			JComboBox<String> normalisationComboBox = (JComboBox<String>) parameterComponents.get(LABEL_NORMALISATION);
			normalisationComboBox.setSelectedItem(conservative.getNormalisation().toString());
			break;
		case PATCH_RECOVERY:
			PatchRecoveryInterpolation patchRecovery = (PatchRecoveryInterpolation) interpolation;
			JFormattedTextField pOInputField = (JFormattedTextField) parameterComponents.get(LABEL_POLYNOMIAL_ORDER);
			pOInputField.setText(String.valueOf(patchRecovery.getPolynomialOrder()));
			JFormattedTextField gOInputField = (JFormattedTextField) parameterComponents.get(LABEL_GAUSS_ORDER);
			gOInputField.setText(String.valueOf(patchRecovery.getGaussOrder()));
			break;
		case FIXED_VALUE:
			FixedValueInterpolation fixedValue = (FixedValueInterpolation) interpolation;
			JFormattedTextField userValueInputField = (JFormattedTextField) parameterComponents.get(LABEL_USER_VALUE);
			userValueInputField.setText(String.valueOf(fixedValue.getUserValue()));
			break;
		default:
			break;
		}
	}
	
	private void setPreselectedInterpolation(Interpolation interpolation) {
		int interpolationIndex = getInterpolationIndexForMethod(interpolation.getInterpolationMethod());
		interpolations[interpolationIndex] = interpolation;
		selectMethod(interpolation.getInterpolationMethod());
		updateParametersWithInterpolation(interpolationIndex, interpolation);
	}
	
	private void selectMethod(InterpolationMethod method) {
		int index = getIndexForMethod(method);
		comboBox.setSelectedIndex(index);
		setVisible(index);
	}
	
	private int getInterpolationIndexForMethod(InterpolationMethod method) {
		for (int i = 1; i < interpolations.length; i++) {
			if (interpolations[i].getInterpolationMethod() == method) {
				return i;
			}
		}
		return -1;
	}
	
	private static int getIndexForMethod(InterpolationMethod method) {
		for (int i = 0; i < comboBoxValues.length; i++) {
			if (comboBoxValues[i].equals(method.toString())) {
				return i;
			}
		}
		return -1;
	}

	private void setVisible(int index) {
		for (int i = 0; i < parameterPanels.length; i++) {
			if (parameterPanels[i] == null) {
				continue;
			}
			parameterPanels[i].setVisible(i == index);
		}
		listener.update();
	}

	private String label() {
		return OPTION + String.valueOf(index);
	}
}
