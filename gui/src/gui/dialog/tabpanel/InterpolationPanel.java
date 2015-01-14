package gui.dialog.tabpanel;

import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.util.HashMap;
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
import xml.interpolation.AverageInterpolation;
import xml.interpolation.ConservativeInterpolation;
import xml.interpolation.ConservativeInterpolation.Normalisation;
import xml.interpolation.FixedValueInterpolation;
import xml.interpolation.Interpolation;
import xml.interpolation.InterpolationMethod;
import xml.interpolation.NNearestNeighborInterpolation;
import xml.interpolation.NNearestNeighborInterpolation.Weighted;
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
	private static final String LABEL_WEIGHTED = "Weighted: ";
	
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

	private static String[] comboBoxValues;
	
	static {
		int size = InterpolationMethod.values().length;
		comboBoxValues = new String[size + 1]; //plus NONE_SELECTED
		
		int i = 0;
		comboBoxValues[0] = NONE_SELECTED;
		for (InterpolationMethod method : InterpolationMethod.values()) {
			comboBoxValues[++i] = method.getName();
		}
	}

	private int index;
	
	private Interpolation interpolation;
	
	private Map<String, JComponent> parameterComponents = new HashMap<String, JComponent>();

	private JComboBox<String> comboBox;

	public interface InterpolationUpdateListener {
		public void onInterpolationUpdate();
	}

	private InterpolationUpdateListener listener;

	private JPanel parametersPanel;
	
	public InterpolationPanel(InterpolationUpdateListener listener, int index) {
		this(listener, index, null);
	}

	public InterpolationPanel(InterpolationUpdateListener listener, int index, Interpolation interpolation) {
		this.index = index;
		this.listener = listener;
		this.interpolation = interpolation;
		createLayout();
	}

	public Interpolation getInterpolation() {
		updateInterpolation();
		return interpolation;
	}

	private void createLayout() {
		// set up a vertical layout
		setLayout(new BoxLayout(this, BoxLayout.PAGE_AXIS));

		// JComboBox selector
		JPanel comboBoxPanel = new JPanel();

		// label
		JLabel label = new JLabel(OPTION + String.valueOf(index));
		comboBoxPanel.add(label);

		// combo box for user selection
		comboBox = new JComboBox<String>(comboBoxValues);
		comboBox.setBorder(new EmptyBorder(5, 5, 5, 5));
		
		comboBoxPanel.add(comboBox);
		add(comboBoxPanel);

		if (interpolation != null) {
			comboBox.setSelectedIndex(getIndexForMethod(interpolation.getMethod()));
			
			JPanel interptnParametersPanel = createParametersPanel();
			if (interptnParametersPanel != null) {
				add(interptnParametersPanel);
				updateParametersWithInterpolation();
			}
		}
		
		comboBox.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent arg0) {
				int index = comboBox.getSelectedIndex();
				
				if (index == DEFAULT_SELECTED_INDEX) { //none_selected
					interpolation = null;
					showParametersPanel(false);
				} else {
					String method = comboBoxValues[index];
					
					interpolation = Default.defaultInterpolation(method);
					showParametersPanel(true);
				}
			}
		});
	}

	protected void showParametersPanel(boolean showPanel) {
		if (parametersPanel != null) {
			remove(parametersPanel);
			listener.onInterpolationUpdate();
		}

		if (showPanel) {
			
			createParametersPanel();
			
			if (parametersPanel != null) {
				add(parametersPanel);
				listener.onInterpolationUpdate();
			}
		}
	}

	private JPanel createParametersPanel() {
		if (interpolation == null) {
			return null;
		}
		
		InterpolationMethod method = interpolation.getMethod();

		parametersPanel = null;
		switch (method) {
		case AVERAGE:
			parametersPanel = new JPanel();
			
			//average partial coverage
			JPanel averagePartialCoveragePanel = new JPanel();
			averagePartialCoveragePanel.add(new JLabel(LABEL_AVERAGE_PARTIAL_COVERAGE));
			JCheckBox averagePartialCoverageCheckBox = new JCheckBox();
			averagePartialCoveragePanel.add(averagePartialCoverageCheckBox);
			parameterComponents.put(LABEL_AVERAGE_PARTIAL_COVERAGE, averagePartialCoverageCheckBox);
			parametersPanel.add(averagePartialCoveragePanel);
			break;
		case N_NEAREST_NEIGHBOR:
			parametersPanel = new JPanel();
			parametersPanel.setLayout(new BoxLayout(parametersPanel, BoxLayout.PAGE_AXIS));
			
			// n parameter
			JPanel nPanel = new JPanel();
			nPanel.add(new JLabel(LABEL_N));
			JFormattedTextField nInputField = new JFormattedTextField();
			nInputField.setColumns(5);
			nInputField.setValue(new Integer(Default.INTERPOLATION_ATTR_N));
			nInputField.setHorizontalAlignment(JTextField.RIGHT);
			nPanel.add(nInputField);
			
			parametersPanel.add(nPanel);
			parameterComponents.put(LABEL_N, nInputField);
			
			// Weighted parameter
			JPanel weightedPanel = new JPanel();
			weightedPanel.add(new JLabel(LABEL_WEIGHTED));
			
			JComboBox<String> weightedComboBox = new JComboBox<String>(new String[] {
					Weighted.DISTANCE_WEIGHTED.toString(), Weighted.ARITHMETIC_AVERAGE.toString() });
			weightedPanel.add(weightedComboBox);
			parameterComponents.put(LABEL_WEIGHTED, weightedComboBox);
			parametersPanel.add(weightedPanel);
			break;
		case CONSERVATIVE:
			parametersPanel = new JPanel();
			parametersPanel.setLayout(new BoxLayout(parametersPanel, BoxLayout.PAGE_AXIS));
			
			//enforced conservation
			JPanel enforcedConsrvnPanel = new JPanel();
			enforcedConsrvnPanel.add(new JLabel(LABEL_ENFORCED_CONSERVATION));
			JCheckBox enforcedConsrvnCheckBox = new JCheckBox(); 
			enforcedConsrvnPanel.add(enforcedConsrvnCheckBox);
			parameterComponents.put(LABEL_ENFORCED_CONSERVATION, enforcedConsrvnCheckBox);
			parametersPanel.add(enforcedConsrvnPanel);
			
			// partial coverage
			JPanel partialCoveragePanel = new JPanel();
			partialCoveragePanel.add(new JLabel(LABEL_PARTIAL_COVERAGE));
			JCheckBox partialCoverageCheckBox = new JCheckBox();
			partialCoveragePanel.add(partialCoverageCheckBox);
			parameterComponents.put(LABEL_PARTIAL_COVERAGE, partialCoverageCheckBox);
			parametersPanel.add(partialCoveragePanel);
			
			// normalisation
			JPanel normalisationPanel = new JPanel();
			normalisationPanel.add(new JLabel(LABEL_NORMALISATION));
			JComboBox<String> normalisationComboBox = new JComboBox<String>(new String[] {
					Normalisation.FRACAREA.toString(), Normalisation.DESTAREA.toString() });
			normalisationPanel.add(normalisationComboBox);
			parameterComponents.put(LABEL_NORMALISATION, normalisationComboBox);
			parametersPanel.add(normalisationPanel);
			break;
		case PATCH_RECOVERY:
			parametersPanel = new JPanel();
			parametersPanel.setLayout(new BoxLayout(parametersPanel, BoxLayout.PAGE_AXIS));
			
			JPanel first = new JPanel(); // TODO: remove all this sequence variables, go for sensible names
			JPanel second = new JPanel();
			
			// polynomial order
			JLabel pOLabel = new JLabel(LABEL_POLYNOMIAL_ORDER);
			JFormattedTextField pOInputField = new JFormattedTextField();
			pOInputField.setColumns(5);
			pOInputField.setValue(new Integer(Default.INTERPOLATION_ATTR_POLYNOMIAL_ORDER));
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
			parametersPanel.add(first);
			parametersPanel.add(second);
			break;
		case FIXED_VALUE:
			parametersPanel = new JPanel();
			// user value
			JLabel userValueLabel = new JLabel(LABEL_USER_VALUE);
			JFormattedTextField userValueInputField = new JFormattedTextField();
			userValueInputField.setColumns(10);
			userValueInputField.setValue(new Double(Default.INTERPOLATION_ATTR_USER_VALUE));
			userValueInputField.setHorizontalAlignment(JTextField.RIGHT);
			parametersPanel.add(userValueLabel);
			parametersPanel.add(userValueInputField);
			parameterComponents.put(LABEL_USER_VALUE, userValueInputField);
			break;
		default:
			break;
		}

		return parametersPanel;
	}

	private void updateInterpolation() {
		if (interpolation == null) { //no interpolation is selected, just return
			return; 
		}
		
		InterpolationMethod method = interpolation.getMethod();
		
		// according to the method, get the parameter values
		switch (method) {
		case AVERAGE:
			JCheckBox averagePartialCoverageCheckBox = (JCheckBox) parameterComponents.get(LABEL_AVERAGE_PARTIAL_COVERAGE);
			boolean averagePartialCoverage = (averagePartialCoverageCheckBox.isSelected());
			interpolation = new AverageInterpolation(averagePartialCoverage);
			break;
		case N_NEAREST_NEIGHBOR:
			JFormattedTextField nInputField = (JFormattedTextField) parameterComponents.get(LABEL_N);
			String nValue = nInputField.getText();
			
			@SuppressWarnings("unchecked")
			JComboBox<String> weightedComboBox = (JComboBox<String>) parameterComponents.get(LABEL_WEIGHTED);
			String weightedValue = (String) weightedComboBox.getSelectedItem();
			
			interpolation = new NNearestNeighborInterpolation(Integer.valueOf(nValue), 
					Weighted.objectFromString(weightedValue));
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
			interpolation = new ConservativeInterpolation(enforcedConservation, 
					partialCoverage, normalisation);
			break;
		case PATCH_RECOVERY:
			JFormattedTextField pOInputField = (JFormattedTextField) parameterComponents.get(LABEL_POLYNOMIAL_ORDER);
			String pOValue = pOInputField.getText();
			JFormattedTextField gOInputField = (JFormattedTextField) parameterComponents.get(LABEL_GAUSS_ORDER);
			String gOValue = gOInputField.getText();
			interpolation = new PatchRecoveryInterpolation(Integer.valueOf(pOValue), Integer.valueOf(gOValue));
			break;
		case FIXED_VALUE:
			JFormattedTextField userValueInputField = (JFormattedTextField) parameterComponents.get(LABEL_USER_VALUE);
			String userValue = userValueInputField.getText();
			interpolation = new FixedValueInterpolation(Double.valueOf(userValue));
			break;
		default:
			break;
		}
	}
	
	private void updateParametersWithInterpolation() {
		InterpolationMethod method = interpolation.getMethod();
		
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
			
			JComboBox<String> weightedCheckBox = (JComboBox<String>) parameterComponents.get(LABEL_WEIGHTED);
			weightedCheckBox.setSelectedItem(nnearestNeighbor.getWeighted().toString());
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
	
	private static int getIndexForMethod(InterpolationMethod method) {
		for (int i = 0; i < comboBoxValues.length; i++) {
			if (comboBoxValues[i].equals(method.getName())) {
				return i;
			}
		}
		return 0;
	}
}
